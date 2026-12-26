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
 * Finds the close paren of an open paren in an #else branch, if the paren was
 * also opened in the #if branch and both share the close paren after the #endif:
 *
 *   #if A
 *      x = foo(1,
 *   #else
 *      x = foo(2,
 *   #endif
 *              3);
 *
 * The close paren was already flagged together with the first open paren, thus
 * it no longer has the type which GetClosingParen() looks for.
 *
 * @param po         Pointer to the open parenthesis
 * @param closetype  The type of a flagged close paren
 *
 * @return The shared close paren or Chunk::NullChunkPtr
 */
static Chunk *get_shared_paren_close(const Chunk *po, E_Token closetype);


static Chunk *get_shared_paren_close(const Chunk *po, E_Token closetype)
{
   if (po->IsNot(E_Token::CT_PAREN_OPEN))
   {
      return(Chunk::NullChunkPtr);
   }
   Chunk *pc = po->GetNext(E_Scope::PREPROC);

   while (  pc->IsNotNullChunk()
         && (  !pc->IsParenClose()
            || pc->GetLevel() != po->GetLevel()))
   {
      pc = pc->GetNext(E_Scope::PREPROC);
   }

   if (pc->Is(closetype))
   {
      return(pc);
   }
   return(Chunk::NullChunkPtr);
} // get_shared_paren_close


Chunk *flag_parens(Chunk *po, PcfFlags flags, E_Token opentype, E_Token parent_type, bool parent_all)
{
   LOG_FUNC_ENTRY();
   Chunk *paren_close;

   paren_close = get_shared_paren_close(po, getMatchingToken(opentype, true));

   if (paren_close->IsNullChunk())
   {
      paren_close = po->GetClosingParen(E_Scope::PREPROC);
   }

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
         paren_close->SetType(getMatchingToken(opentype, true));
      }

      if (parent_type != E_Token::CT_NONE)
      {
         po->SetParentType(parent_type);
         paren_close->SetParentType(parent_type);
      }
   }
   return(paren_close->GetNextNcNnl(E_Scope::PREPROC));
} // flag_parens
