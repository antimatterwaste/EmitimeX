#include "system_usage.h"
#include <windows.h>
#include <QCoreApplication>
#include <QTime>

//////////////////////////////////////////////////////////////////////////////

bool SystemUsage::m_first_get_CPU_utility = true;
bool SystemUsage::first_get_certain_cpu_utility_ = true;
PDH_RAW_COUNTER SystemUsage::m_last_rawData;

//////////////////////////////////////////////////////////////////////////////

SystemUsage::SystemUsage() {}

SystemUsage::~SystemUsage() {}

double SystemUsage::GetCPUUsageByPdh() {
  double cpu_usage;
  HQUERY hQuery;
  HCOUNTER hCounter;
  DWORD counterType;
  PDH_RAW_COUNTER rawData;

  PdhOpenQuery(nullptr, 0, &hQuery);  //开始查询
  const wchar_t* query_str{};
  query_str = L"\\Processor Information(_Total)\\% Processor Utility";
  PdhAddCounter(hQuery, query_str, NULL, &hCounter);
  PdhCollectQueryData(hQuery);
  PdhGetRawCounterValue(hCounter, &counterType, &rawData);

  if (m_first_get_CPU_utility) {  //需要获得两次数据才能计算CPU使用率
    cpu_usage = 0;
    m_first_get_CPU_utility = false;
  } else {
    PDH_FMT_COUNTERVALUE fmtValue;
    PdhCalculateCounterFromRawValue(hCounter, PDH_FMT_DOUBLE, &rawData,
                                    &m_last_rawData, &fmtValue);  //计算使用率
    cpu_usage = fmtValue.doubleValue;                             //传出数据
    if (cpu_usage > 100) cpu_usage = 100;
  }
  m_last_rawData = rawData;  //保存上一次数据
  PdhCloseQuery(hQuery);     //关闭查询
  return cpu_usage;
}

int SystemUsage::GetRamPercentage() {
  int percent{0};
  MEMORYSTATUSEX statex;
  statex.dwLength = sizeof(statex);
  GlobalMemoryStatusEx(&statex);
  percent = static_cast<int>(statex.dwMemoryLoad);
  //  memoryAll = statex.ullTotalPhys / MB;
  //  memoryFree = statex.ullAvailPhys / MB;
  //  memoryUse = memoryAll - memoryFree;
  return percent;
}
