#ifndef DICTIONARY_H
#define DICTIONARY_H

//////////////////////////////////////////////////////////////////////////////

#include <QSqlDatabase>
#include <QStringList>
#include <QThread>
#include <memory>
#include <vector>

//////////////////////////////////////////////////////////////////////////////

class DictReqThread : public QThread {
  Q_OBJECT

 public:
  DictReqThread(QObject* parent = nullptr, QSqlDatabase* db = nullptr);
  void set_req_str(const QString& input);

 signals:
  void response_suggestion(const QStringList& list);

 protected:
  void run();

 private:
  QString req_str_;
  QSqlDatabase* db_;
};

//////////////////////////////////////////////////////////////////////////////

struct QueryRecord {
  QString word;
  QString translation;
  QString definition;
  QString phonetic;
  QueryRecord() {}
  const QueryRecord& operator=(const QueryRecord& other) {
    if (this == &other) {
      return *this;
    }
    word = other.word;
    translation = other.translation;
    definition = other.definition;
    phonetic = other.phonetic;
    return *this;
  }
  QueryRecord(const QueryRecord& other) { *this = other; }
};
typedef std::shared_ptr<QueryRecord> QueryRecordPtr;

//////////////////////////////////////////////////////////////////////////////

struct QueryResult {
  bool is_search_for_EN;
  std::vector<QueryRecordPtr> record_list;
  QueryResult() { is_search_for_EN = true; }
  const QueryResult& operator=(const QueryResult& other) {
    if (this == &other) {
      return *this;
    }
    is_search_for_EN = other.is_search_for_EN;
    record_list = other.record_list;
    return *this;
  }
  QueryResult(const QueryResult& other) { *this = other; }
};
typedef std::shared_ptr<QueryResult> QueryResultPtr;

//////////////////////////////////////////////////////////////////////////////

class Dictionary : public QObject {
  Q_OBJECT
 public:
  static Dictionary* instance();
  QueryResultPtr query(const QString& input);
  void request_suggestion_list(const QString& input);
  static QString get_sql_query_suggestion(const QString& input);
  static QString get_sql_query_suggestion_full(const QString& input);

 signals:
  void response_suggestoins(const QStringList& list);

 private:
  explicit Dictionary(QObject* parent = nullptr);

  QString get_sql_query_EN(const QString& str_EN);
  QString get_sql_query_ZH_specialized(const QString& str_ZH);
  QString get_sql_query_ZH_full(const QString& str_ZH);

 private:
  QSqlDatabase db_;
  QString db_path_;
  DictReqThread* req_suggestion_thread_;
};

//////////////////////////////////////////////////////////////////////////////

#endif  // DICTIONARY_H;
