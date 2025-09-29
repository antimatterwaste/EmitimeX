#include "dictionary.h"
#include <QApplication>
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>

//////////////////////////////////////////////////////////////////////////////

Dictionary *Dictionary::instance() {
  static Dictionary instance;
  return &instance;
}

QueryResultPtr Dictionary::query(const QString &input) {
  QueryResultPtr res = std::make_shared<QueryResult>();
  do {
    if (db_.isOpen()) {
      break;
    }
    if (db_path_.isEmpty()) {
      return res;
    }
    db_ = QSqlDatabase::addDatabase("QSQLITE", db_path_);
    db_.setDatabaseName(db_path_);
    if (!db_.open()) {
      return res;
    }
  } while (0);
  bool is_zh = true;
  for (int i = 0; i < input.size(); i++) {
    QChar c = input.at(i);
    ushort uNum = c.unicode();
    if (uNum < 0x4E00 || uNum > 0x9FA5) {
      is_zh = false;
    }
  }
  QString sql =
      is_zh ? get_sql_query_ZH_specialized(input) : get_sql_query_EN(input);
  res->is_search_for_EN = !is_zh;

  QSqlQuery query = db_.exec(sql);
  auto parse = [&]() {
    while (query.next()) {
      QSqlRecord record = query.record();
      int field_count = record.count();
      QVariant value;
      QueryRecordPtr simplified_record = std::make_shared<QueryRecord>();
      for (int i = 0; i < field_count; ++i) {
        QString field_name = record.fieldName(i);
        QString value = record.value(i).toString();
        if (field_name == "definition") {
          simplified_record->definition = value;
        } else if (record.fieldName(i) == "translation") {
          simplified_record->translation = value;
        } else if (record.fieldName(i) == "word") {
          simplified_record->word = value;
        } else if (record.fieldName(i) == "phonetic") {
          simplified_record->phonetic = value;
        }
      }
      res->record_list.push_back(simplified_record);
    }
  };
  parse();
  if (is_zh && res->record_list.empty()) {
    query = db_.exec(get_sql_query_ZH_full(input));
    parse();
  }
  return res;
}

void Dictionary::request_suggestion_list(const QString &input) {
  if (!req_suggestion_thread_) {
    req_suggestion_thread_ = new DictReqThread(this, &db_);
    connect(req_suggestion_thread_, &DictReqThread::response_suggestion, this,
            &Dictionary::response_suggestoins);
  }
  if (req_suggestion_thread_->isRunning()) {
    req_suggestion_thread_->quit();
    req_suggestion_thread_->wait();
  }
  req_suggestion_thread_->set_req_str(input);
  req_suggestion_thread_->start();
}

Dictionary::Dictionary(QObject *parent)
    : QObject(parent),
      db_path_(QApplication::applicationDirPath() +
               "/resources/data/dictionary.db"),
      req_suggestion_thread_(nullptr) {
  do {
    if (db_.isOpen() || db_path_.isEmpty()) {
      break;
    }
    db_ = QSqlDatabase::addDatabase("QSQLITE", db_path_);
    db_.setDatabaseName(db_path_);
    db_.open();
  } while (0);
}

QString Dictionary::get_sql_query_suggestion(const QString &input) {
  return QString(
             "SELECT * FROM stardict WHERE (oxford "
             ">= 1 OR collins >= 1 OR tag LIKE '%zk%' OR tag LIKE '%gk%' OR "
             "tag "
             "LIKE '%cet4%' OR tag LIKE '%cet6%') AND "
             "word LIKE '%%1%' LIMIT 10")
      .arg(input);
}

QString Dictionary::get_sql_query_suggestion_full(const QString &input) {
  return QString("SELECT * FROM stardict WHERE word LIKE '%%1%' LIMIT 10")
      .arg(input);
}

QString Dictionary::get_sql_query_EN(const QString &str_EN) {
  return QString("SELECT * FROM stardict WHERE sw = '%1'").arg(str_EN);
}

QString Dictionary::get_sql_query_ZH_specialized(const QString &str_ZH) {
  return QString(
             "SELECT * FROM stardict WHERE (oxford "
             ">= 1 OR collins >= 1 OR tag LIKE '%zk%' OR tag LIKE '%gk%' OR "
             "tag "
             "LIKE '%cet4%' OR tag LIKE '%cet6%') AND "
             "translation LIKE '%%1%' LIMIT 10")
      .arg(str_ZH);
}

QString Dictionary::get_sql_query_ZH_full(const QString &str_ZH) {
  return QString(
             "SELECT * FROM stardict WHERE "
             "translation LIKE '%%1%' LIMIT 10")
      .arg(str_ZH);
}

DictReqThread::DictReqThread(QObject *parent, QSqlDatabase *db)
    : QThread(parent), req_str_(""), db_(db) {}

void DictReqThread::set_req_str(const QString &input) { req_str_ = input; }

void DictReqThread::run() {
  if (!db_ || !db_->isOpen() || req_str_.isEmpty()) {
    return;
  }
  QString sql = Dictionary::get_sql_query_suggestion(req_str_);
  QSqlQuery query = db_->exec(sql);
  QStringList list;
  auto parse_query = [&]() {
    while (query.next()) {
      QSqlRecord record = query.record();
      int field_count = record.count();
      QVariant value;
      for (int i = 0; i < field_count; ++i) {
        QString field_name = record.fieldName(i);
        QString value = record.value(i).toString();
        if (record.fieldName(i) == "word") {
          list << value;
        }
      }
    }
  };

  parse_query();

  if (list.isEmpty()) {
    sql = Dictionary::get_sql_query_suggestion_full(req_str_);
    query = db_->exec(sql);
  }

  parse_query();

  if (!list.isEmpty()) {
    emit response_suggestion(list);
  }
}
