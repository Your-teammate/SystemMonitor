#include "linux_parser.h"
#include "processor.h"

float Processor::Utilization() {
  return (LinuxParser::Jiffies() - LinuxParser::IdleJiffies()) / (float)LinuxParser::Jiffies();
}