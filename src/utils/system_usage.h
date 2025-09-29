#ifndef SYSTEMUSAGE_H
#define SYSTEMUSAGE_H

//////////////////////////////////////////////////////////////////////////////

#include <pdh.h>
#include <pdhmsg.h>
#include <QVariant>

class SystemUsage {
 public:
  SystemUsage();
  ~SystemUsage();

 public:
  static double GetCPUUsageByPdh();
  static int GetRamPercentage();

 private:
  static PDH_RAW_COUNTER m_last_rawData;  //保存计算CPU使用率的上一次数据
  static bool m_first_get_CPU_utility;
  static bool first_get_certain_cpu_utility_;
};

//////////////////////////////////////////////////////////////////////////////

#endif  // SYSTEMUSAGE_H
