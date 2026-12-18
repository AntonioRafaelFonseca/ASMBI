#pragma once

#include <iostream>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <bitset>
#include <iomanip>
#include <filesystem>

namespace fs = std::filesystem;

struct substitution
{
  std::string name;
  std::string value;
};

std::vector<substitution> substitutions;
std::string defFilepath="";
/*
DEF (NAME)(TARGET)
*/

struct LBL
{
  std::string name;
  int pcIndex;
};

inline std::vector<LBL> GlobalLabels;

inline int findLabel(std::string s, int tokenLocIndex, bool inVec=0)
{
  for(std::size_t i = 0; i < GlobalLabels.size(); i++)
  {
    auto l = GlobalLabels.at(i);
    if (l.name == s && !inVec) return l.pcIndex;
    if (l.name == s && inVec) return static_cast<int>(i);
  }
  if(s=="main")
  {
    std::cerr << "\n[ERROR] No main label found suggest adding \"lbl main\" at the start of the program";
    exit(1);
  }
  else
  {
    std::cerr << "\n[ERROR] Token: " << std::bitset<16>(tokenLocIndex) << " - " << tokenLocIndex << " Invalid label '" << s << "'";
    exit(1);
  }
  return INT_MAX;
}

inline std::string replaceStr(std::string& c, const std::string a, const std::string b) {
  if (a.empty()) return "";
  size_t pos = c.find(a);
  while (pos != std::string::npos) {
      c.replace(pos, a.length(), b);
      pos = c.find(a, pos + b.length());
  }
  return c;
}


inline std::string readFile(const char* filePath)
{
    try
    {
        std::filesystem::path path(filePath);

        if (path.is_relative())
            path = std::filesystem::current_path() / path;

        std::ifstream file(path, std::ios::binary);

        if (!file.is_open())
        {
            std::cerr << "\n[ERROR] Could not open: "
                      << path.string() << '\n';
            return "";
        }

        return std::string(
            std::istreambuf_iterator<char>(file),
            std::istreambuf_iterator<char>()
        );
    }
    catch (const std::exception& e)
    {
        std::cerr << "\n[ERROR] " << e.what() << '\n';
        return "";
    }
}

void parseSubstitutions(std::string_view defs) {
  
  std::size_t pos = 0;

  while (pos < defs.size()) {
      std::size_t open1 = defs.find('(', pos);
      if (open1 == std::string_view::npos) break;

      std::size_t close1 = defs.find(')', open1 + 1);
      if (close1 == std::string_view::npos) break;

      std::size_t open2 = defs.find('(', close1 + 1);
      if (open2 == std::string_view::npos) break;

      std::size_t close2 = defs.find(')', open2 + 1);
      if (close2 == std::string_view::npos) break;

      std::string key(defs.substr(open1 + 1, close1 - (open1 + 1)));
      std::string value(defs.substr(open2 + 1, close2 - (open2 + 1)));

      substitutions.push_back({std::move(key), std::move(value)});

      pos = close2 + 1;
  }
}


inline std::string removeComments(const std::string& source)
{
    std::string result;
    result.reserve(source.size());

    enum State
    {
        NORMAL,
        SINGLE_LINE,
        MULTI_LINE,
        HASH_LINE
    };

    State state = NORMAL;

    for (size_t i = 0; i < source.size(); i++)
    {
        char c = source[i];
        char next = (i + 1 < source.size()) ? source[i + 1] : '\0';

        if (state == NORMAL)
        {
            if (c == '/' && next == '/')
            {
                state = SINGLE_LINE;
                i++;
            }
            else if (c == '#')
            {
                state = HASH_LINE;
            }
            else if (c == '/' && next == '*')
            {
                state = MULTI_LINE;
                i++;
            }
            else
            {
                result += c;
            }
        }
        else if (state == SINGLE_LINE)
        {
            if (c == '\n')
            {
                result += '\n';
                state = NORMAL;
            }
        }
        else if (state == HASH_LINE)
        {
            if (c == '\n')
            {
                result += '\n';
                state = NORMAL;
            }
        }
        else if (state == MULTI_LINE)
        {
            if (c == '*' && next == '/')
            {
                state = NORMAL;
                i++;
            }
            else if (c == '\n')
            {
                result += '\n';
            }
        }
    }

    return result;
}


inline std::string readsimplifyCode(const char* filePath)
{
    namespace fs = std::filesystem;

    // Get absolute source path
    fs::path sourcePath = fs::absolute(filePath);

    std::string dest = readFile(sourcePath.string().c_str());
    dest = removeComments(dest);
    if (dest.empty())
    {
        std::cerr << "[ERROR] Source file is empty\n";
        exit(1);
    }

    // Extract DEF file path from first line
    size_t newline = dest.find('\n');

    if (newline == std::string::npos)
    {
        std::cerr << "[ERROR] Missing DEF file path\n";
        exit(1);
    }

    defFilepath = dest.substr(0, newline);

    defFilepath = removeComments(defFilepath);
    if(defFilepath != "NULL"){
    // Remove Windows CR if present
    if (!defFilepath.empty() &&
        defFilepath.back() == '\r')
    {
        defFilepath.pop_back();
    }

    // Resolve DEF path relative to source file
    fs::path defsPath(defFilepath);

    if (defsPath.is_relative())
        defsPath = sourcePath.parent_path() / defsPath;

    // Read definitions
    std::string defs = readFile(defsPath.string().c_str());

    if (defs.empty())
    {
        std::cerr << "[ERROR] Could not read DEF file: "
                  << defsPath.string() << '\n';
        exit(1);
    }

    parseSubstitutions(defs);
    // Remove DEF path header from source
    dest.erase(0, newline + 1);
    // Apply substitutions
    for (auto& sub : substitutions)
    {
        replaceStr(dest, sub.name, sub.value);
    }
    }
    else {replaceStr(dest, "NULL", "");};
    // Binary formatting
    replaceStr(dest, "0 0", "00");
    replaceStr(dest, "0 1", "01");
    replaceStr(dest, "1 0", "10");
    replaceStr(dest, "1 1", "11");
    replaceStr(dest, "0b 0", "0b0");
    replaceStr(dest, "0b 1", "0b1");

    // Formatting
    replaceStr(dest, "  ", "\n");
    replaceStr(dest, " ", "\n");
    replaceStr(dest, "\t", "\n");
    replaceStr(dest, ":", "\n:");
    replaceStr(dest, ",", "\n,");
    replaceStr(dest, "\n\n", "\n");
    // Constants
    replaceStr(dest, "DISP_ADDR", "0xbffe");
    replaceStr(dest, "CLOCK_ADDR", "0x0");
    replaceStr(dest, "BG_ADDR", "0xbffd");
    replaceStr(dest, "INPUT_ADDR", "0x01");
    replaceStr(dest, "SOUND_ADDR", "0x02");

    return dest;
}
