#include <unistd.h>
#include <cctype>
#include <sstream>
#include <string>
#include <vector>

#include "linux_parser.h"
#include "process.h"

using std::string;
using std::to_string;
using std::vector;

int Process::Pid() { return pid_; }

float Process::CpuUtilization() {
  // time, spent on process in seconds / time, elapsed since process started
  return LinuxParser::ActiveJiffies(pid_) / sysconf(_SC_CLK_TCK) / (float)Process::UpTime();
}

string Process::Command() { return LinuxParser::Command(pid_); }

string Process::Ram() { return LinuxParser::Ram(pid_); }

string Process::User() { return LinuxParser::User(pid_); }

long int Process::UpTime() { return LinuxParser::UpTime(pid_); }

bool Process::operator<(Process& a) { return Process::CpuUtilization() < a.CpuUtilization(); }