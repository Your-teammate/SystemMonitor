#include <dirent.h>
#include <unistd.h>
#include <cmath>
#include <string>
#include <vector>

#include "linux_parser.h"

using std::stof;
using std::string;
using std::to_string;
using std::vector;

string LinuxParser::OperatingSystem() {
  string line;
  string key;
  string value;
  std::ifstream filestream(kOSPath);
  if (filestream.is_open()) {
    while (std::getline(filestream, line)) {
      std::replace(line.begin(), line.end(), ' ', '_');
      std::replace(line.begin(), line.end(), '=', ' ');
      std::replace(line.begin(), line.end(), '"', ' ');
      std::istringstream linestream(line);
      while (linestream >> key >> value) {
        if (key == "PRETTY_NAME") {
          std::replace(value.begin(), value.end(), '_', ' ');
          return value;
        }
      }
    }
  }
  return value;
}

string LinuxParser::Kernel() {
  string os, version, kernel;
  string line;
  std::ifstream filestream(kProcDirectory + kVersionFilename);
  if (filestream.is_open()) {
    std::getline(filestream, line);
    std::istringstream linestream(line);
    linestream >> os >> version >> kernel;
  }
  return kernel;
}

vector<int> LinuxParser::Pids() {
  vector<int> pids;
  DIR* directory = opendir(kProcDirectory.c_str());
  struct dirent* file;
  while ((file = readdir(directory)) != nullptr) {
    // Is this a directory?
    if (file->d_type == DT_DIR) {
      // Is every character of the name a digit?
      string filename(file->d_name);
      if (std::all_of(filename.begin(), filename.end(), isdigit)) {
        int pid = stoi(filename);
        pids.push_back(pid);
      }
    }
  }
  closedir(directory);
  return pids;
}

float LinuxParser::MemoryUtilization() {
  string key, value;
  string line;
  int total_memory, free_memory;
  std::ifstream filestream(kProcDirectory + kMeminfoFilename);
  if (filestream.is_open()) {
    std::getline(filestream, line);
    std::istringstream linestream(line);
    linestream >> key >> value;
    total_memory = stoi(value);
    std::getline(filestream, line);
    linestream.str(line);
    linestream >> key >> value;
    free_memory = stoi(value);
    return (total_memory - free_memory) / (float)total_memory;
  }
  return 0;
}

long LinuxParser::UpTime() {
  long uptime = 0;
  std::ifstream filestream(kProcDirectory + kUptimeFilename);
  if (filestream.is_open()) {
    string line;
    std::getline(filestream, line);
    std::istringstream linestream(line);
    linestream >> uptime;
  }
  return uptime;
}

long LinuxParser::Jiffies() {
  return LinuxParser::ActiveJiffies() + LinuxParser::IdleJiffies();
}

long LinuxParser::ActiveJiffies(int pid) {
  long active_jiffies = 0;
  string line;
  string value;
  std::ifstream filestream(kProcDirectory + to_string(pid) + kStatFilename);
  if (filestream.is_open()) {
    std::getline(filestream, line);
    std::istringstream linestream(line);
    // skipping to the required values
    for (int i = 0; i < 14; i++) {
      linestream >> value;
    }
    // adding up the required values
    for (int i = 13; i < 17; i++) {
      active_jiffies += stol(value);
      linestream >> value;
    }
  }
  return active_jiffies;
}

long LinuxParser::ActiveJiffies() {
  long active_jiffies = 0;
  vector<string> cpu_util{LinuxParser::CpuUtilization()};
  for (int i = 0; i < 10; i++) {
    if (i != 3 && i != 4) {
      active_jiffies += stol(cpu_util[i]);
    }
  }
  return active_jiffies;
}

long LinuxParser::IdleJiffies() {
  vector<string> cpu_util{LinuxParser::CpuUtilization()};
  return stol(cpu_util[3]) + stol(cpu_util[4]);  // "idle" + "iowait"
}

vector<string> LinuxParser::CpuUtilization() {
  string line;
  string key, value;
  vector<string> cpu_util{"0", "0", "0", "0", "0", "0", "0", "0", "0", "0"};
  std::ifstream filestream(kProcDirectory + kStatFilename);
  if (filestream.is_open()) {
    std::getline(filestream, line);
    std::istringstream linestream(line);
    linestream >> key;
    for (int i = 0; i < 10; i++) {
      linestream >> value;
      cpu_util[i] = value;
    }
  }
  return cpu_util;
}

int LinuxParser::TotalProcesses() {
  string key, value;
  string line;
  std::ifstream filestream(kProcDirectory + kStatFilename);
  std::istringstream linestream;
  if (filestream.is_open()) {
    while (key != "processes") {
      std::getline(filestream, line);
      linestream.str(line);
      linestream >> key;
    }
    linestream >> value;
    return stoi(value);
  }
  return 0;
}

int LinuxParser::RunningProcesses() {
  string key, value;
  string line;
  std::ifstream filestream(kProcDirectory + kStatFilename);
  std::istringstream linestream;
  if (filestream.is_open()) {
    while (key != "procs_running") {
      std::getline(filestream, line);
      linestream.str(line);
      linestream >> key;
    }
    linestream >> value;
    return stoi(value);
  }
  return 0;
}

string LinuxParser::Command(int pid) {
  string command;
  std::ifstream filestream(kProcDirectory + to_string(pid) + kCmdlineFilename);
  if (filestream.is_open()) {
    std::getline(filestream, command);
  }
  return command;
}

string LinuxParser::Ram(int pid) {
  string key, value;
  string line;
  std::ifstream filestream(kProcDirectory + to_string(pid) + kStatusFilename);
  std::istringstream linestream;
  if (filestream.is_open()) {
    while (key != "VmSize:") {
      std::getline(filestream, line);
      linestream.str(line);
      linestream >> key;
    }
    linestream >> value;
  }
  // converting to megabytes and flooring the value
  value.pop_back();
  value.pop_back();
  value.pop_back();
  if (value == "") {
    return "0";
  }
  return value;
}

string LinuxParser::Uid(int pid) {
  string key, value;
  string line;
  std::ifstream filestream(kProcDirectory + to_string(pid) + kStatusFilename);
  std::istringstream linestream;
  if (filestream.is_open()) {
    while (key != "Uid:") {
      std::getline(filestream, line);
      linestream.str(line);
      linestream >> key;
    }
    linestream >> value;
  }
  return value;
}

string LinuxParser::User(int pid) {
  string uid = LinuxParser::Uid(pid);
  string user, value, skip;
  string line;
  std::ifstream filestream(kPasswordPath);
  if (filestream.is_open()) {
    while (value != uid) {
      std::getline(filestream, user, ':');
      std::getline(filestream, value, ':');
      if (value == "x") {
        std::getline(filestream, value, ':');
      }
      std::getline(filestream, skip);
    }
  }
  return user;
}

long LinuxParser::UpTime(int pid) {
  string line;
  string value;
  std::ifstream filestream(kProcDirectory + to_string(pid) + kStatFilename);
  if (filestream.is_open()) {
    std::getline(filestream, line);
    std::istringstream linestream(line);
    // skipping to starttime value
    for (int i = 0; i < 22; i++) {
      linestream >> value;
    }
    return LinuxParser::UpTime() - stoi(value) / sysconf(_SC_CLK_TCK);  // system_uptime - process_start_time
  }
  return 0;
}