/**
 * @file compat_posix.cpp
 * Compatibility functions for POSIX
 *
 * @author  Ben Gardner
 * @license GPL v2+
 */

#ifndef WIN32

#include <cerrno>
#include <string>
#include <unistd.h>
#include <vector>

#include "uncrustify_types.h"


bool unc_getcwd(std::string &cwd)
{
   // Grow the buffer until the path fits
   std::vector<char> buf(256);

   while (getcwd(buf.data(), buf.size()) == nullptr)
   {
      if (errno != ERANGE)
      {
         return(false);
      }
      buf.resize(buf.size() * 2);
   }
   cwd = buf.data();
   return(true);
}


bool unc_getenv(const char *name, std::string &str)
{
   const char *val = getenv(name);

   if (val != nullptr)
   {
      str = val;
      return(true);
   }
   return(false);
}


bool unc_homedir(std::string &home)
{
   return(unc_getenv("HOME", home));
}


void convert_log_zu2lu(char *fmt)
{
   UNUSED(fmt);
   // nothing to do
}

#endif /* ifndef WIN32 */
