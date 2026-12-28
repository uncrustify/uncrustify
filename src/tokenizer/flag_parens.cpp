/**
 * @file flag_parens.cpp
 *
 * @author  Guy Maurel
 * @license GPL v2+
 */

#include "tokenizer/flag_parens.h"

#include "chunk.h"
#include "uncrustify.h"


/**
 * Finds the close paren of an open paren.
 *
 * As for the parse frames, the code after an #endif continues from the #if part.
 * Thus the #else and #elif parts are skipped, except the one with the open paren.
 *
 * @param      po        Pointer to the open parenthesis
 * @param[out] else_end  The preproc which ends the #else or #elif part with the
 *                       open paren, if the close paren is not in the same part.
 *                       Then the close paren belongs to the #if part.
 *
 * @return The close paren or Chunk::NullChunkPtr
 */
static Chunk *find_paren_close(Chunk *po, Chunk * &else_end);


/**
 * Checks if a part of an #if block starts with #else or #elif.
 *
 * @param pc  Pointer to the preproc which ends the part
 */
static bool is_end_of_else(const Chunk *pc);


/**
 * Returns the #endif of the given #else or #elif
 */
static Chunk *skip_else(Chunk *pc);


static bool is_end_of_else(const Chunk *pc)
{
   size_t depth = 0;

   for (pc = pc->GetPrev(); pc->IsNotNullChunk(); pc = pc->GetPrev())
   {
      if (pc->IsNot(E_Token::CT_PREPROC))
      {
         continue;
      }
      const E_Token type = pc->GetParentType();

      if (type == E_Token::CT_PP_ENDIF)
      {
         depth++;
      }
      else if (  depth == 0
              && (  type == E_Token::CT_PP_ELSE
                 || type == E_Token::CT_PP_IF))
      {
         return(type == E_Token::CT_PP_ELSE);
      }
      else if (type == E_Token::CT_PP_IF)
      {
         depth--;
      }
   }

   return(false);
} // is_end_of_else


static Chunk *skip_else(Chunk *pc)
{
   size_t depth = 0;

   for (pc = pc->GetNext(); pc->IsNotNullChunk(); pc = pc->GetNext())
   {
      if (pc->IsNot(E_Token::CT_PREPROC))
      {
         continue;
      }

      if (pc->GetParentType() == E_Token::CT_PP_IF)
      {
         depth++;
      }
      else if (pc->GetParentType() == E_Token::CT_PP_ENDIF)
      {
         if (depth == 0)
         {
            break;
         }
         depth--;
      }
   }

   return(pc);
} // skip_else


static Chunk *find_paren_close(Chunk *po, Chunk * &else_end)
{
   else_end = Chunk::NullChunkPtr;

   if (po->TestFlags(PCF_IN_PREPROC))
   {
      return(po->GetClosingParen(E_Scope::PREPROC));
   }
   const E_Token closetype = getMatchingToken(po->GetType(), true);
   Chunk         *part_end = Chunk::NullChunkPtr;
   size_t        depth     = 0;

   for (Chunk *pc = po->GetNext(); pc->IsNotNullChunk(); pc = pc->GetNext())
   {
      if (pc->Is(E_Token::CT_PREPROC))
      {
         const E_Token type = pc->GetParentType();

         if (type == E_Token::CT_PP_IF)
         {
            depth++;
         }
         else if (  type == E_Token::CT_PP_ELSE
                 || type == E_Token::CT_PP_ENDIF)
         {
            if (depth > 0)
            {
               depth--;
            }
            else if (part_end->IsNullChunk())
            {
               part_end = pc;
            }

            if (type == E_Token::CT_PP_ELSE)
            {
               pc = skip_else(pc);
            }
         }
      }
      else if (  !pc->TestFlags(PCF_IN_PREPROC)
              && pc->GetLevel() == po->GetLevel()
              && (  pc->Is(closetype)
                 || (  closetype == E_Token::CT_PAREN_CLOSE
                    && pc->IsParenClose()
                    && part_end->IsNotNullChunk())))
      {
         if (  part_end->IsNotNullChunk()
            && is_end_of_else(part_end))
         {
            else_end = part_end;
         }
         return(pc);
      }
   }

   return(Chunk::NullChunkPtr);
} // find_paren_close


Chunk *flag_parens(Chunk *po, PcfFlags flags, E_Token opentype, E_Token parent_type, bool parent_all)
{
   LOG_FUNC_ENTRY();
   Chunk *else_end;
   Chunk *paren_close = find_paren_close(po, else_end);

   if (paren_close->IsNullChunk())
   {
      LOG_FMT(LERR, "%s(%d): no match for '%s' at [%zu:%zu]",
              __func__, __LINE__, po->GetLogText(), po->GetOrigLine(), po->GetOrigCol());
      log_func_stack_inline(LERR);
      return(Chunk::NullChunkPtr);
   }
   LOG_FMT(LFLPAREN, "%s(%d): between  po is '%s', orig line is %zu, orig col is %zu, and\n",
           __func__, __LINE__, po->GetLogText(), po->GetOrigLine(), po->GetOrigCol());
   LOG_FMT(LFLPAREN, "%s(%d): paren_close is '%s', orig line is %zu, orig col is %zu, type is %s, parent type is %s\n",
           __func__, __LINE__, paren_close->GetLogText(), paren_close->GetOrigLine(), paren_close->GetOrigCol(),
           get_token_name(opentype), get_token_name(parent_type));
   log_func_stack_inline(LFLPAREN);

   // the last chunk must be also modified. Issue #2149
   Chunk const *after_paren_close = paren_close->GetNext();

   // keep what the #if part set after the #endif
   const bool in_else = else_end->IsNotNullChunk();

   if (in_else)
   {
      after_paren_close = else_end->GetNextNcNnlNpp();
   }

   if (po != paren_close)
   {
      if (  flags != PCF_NONE
         || (  parent_all
            && parent_type != E_Token::CT_NONE))
      {
         Chunk *pc;

         //for (pc = po;
         for (pc = po->GetNext(E_Scope::PREPROC);
              pc->IsNotNullChunk() && pc != after_paren_close;
              pc = pc->GetNext(E_Scope::PREPROC))
         {
            pc->SetFlagBits(flags);

            if (parent_all)
            {
               pc->SetParentType(parent_type);
            }
         }
      }

      if (opentype != E_Token::CT_NONE)
      {
         po->SetType(opentype);

         if (!in_else)
         {
            paren_close->SetType(getMatchingToken(opentype, true));
         }
      }

      if (parent_type != E_Token::CT_NONE)
      {
         po->SetParentType(parent_type);

         if (!in_else)
         {
            paren_close->SetParentType(parent_type);
         }
      }
   }
   return(paren_close->GetNextNcNnl(E_Scope::PREPROC));
} // flag_parens
