/**
 * @file remove_duplicate_include.cpp
 *
 * @author  Guy Maurel
 *          October 2015, 2016
 * @license GPL v2+
 */

#include "remove_duplicate_include.h"

#include "chunk.h"
#include "uncrustify.h"
#include <string>
#include <unordered_map>


static Chunk *remove_include_line(Chunk *preproc)
{
   const std::size_t line = preproc->GetOrigLine();

   while (preproc->IsNotNullChunk() && preproc->GetOrigLine() == line)
   {
      Chunk *next = preproc->GetNext();
      Chunk::Delete(preproc);
      preproc = next;
   }
   return(preproc);
}


void remove_duplicate_include()
{
   LOG_FUNC_ENTRY();

   // A null pointer marks a header with at least one commented include.
   std::unordered_map<std::string, Chunk *> includes;
   Chunk                                    *preproc = Chunk::NullChunkPtr;
   Chunk                                    *pc      = Chunk::GetHead();

   while (pc->IsNotNullChunk())
   {
      if (pc->Is(E_Token::CT_PREPROC))
      {
         preproc = pc;
      }

      if (!pc->Is(E_Token::CT_PP_INCLUDE))
      {
         pc = pc->GetNext();
         continue;
      }
      Chunk *header = pc->GetNextNc();
      Chunk *end    = pc->GetNextNl();

      if (header == end)
      {
         pc = end;
         continue;
      }
      bool has_comment = false;

      for (Chunk *part = preproc->GetNext(); part != end; part = part->GetNext())
      {
         if (part->IsComment())
         {
            has_comment = true;
            break;
         }
      }

      auto result = includes.emplace(header->GetLogText(), has_comment ? nullptr : preproc);

      if (!result.second)
      {
         if (!has_comment)
         {
            pc = remove_include_line(preproc);
            continue;
         }
         Chunk *&plain = result.first->second;

         if (plain != nullptr)
         {
            remove_include_line(plain);
            plain = nullptr;
         }
      }
      pc = end;
   }
} // remove_duplicate_include
