/**
 * @file func_proto.cpp
 *
 * @author  Guy Maurel
 * @author  Ben Gardner
 * @license GPL v2+
 */

#include "align/func_proto.h"

#include "align/span_num_resolve.h"
#include "align/stack.h"
#include "align/tools.h"
#include "log_rules.h"
#include <algorithm>
#include <vector>

constexpr static auto LCURRENT = LALPROTO;


using namespace uncrustify;


/**
 * Whether 'pc' follows another function name or a variable definition on its
 * line, at the same level and brace level: aligning both names on the same
 * line would glue the second one to its return type ('int g(); inthh();'),
 * or move it further on each run with align_var_def ('int x; long yy();').
 * A newline at a deeper level than 'pc', as in a parameter list or in a
 * function body, does not end the line.
 */
static bool is_after_decl_on_line(Chunk const *pc)
{
   // whether a statement ends between 'tmp' and 'pc': the tokenizer can also
   // mark the return type of a prototype as a variable definition, as
   // 'string' in 'static std::string&& get();'
   bool after_end = false;

   for (const Chunk *tmp = pc->GetPrev(); tmp->IsNotNullChunk(); tmp = tmp->GetPrev())
   {
      if (  tmp->IsNewline()
         && tmp->GetLevel() <= pc->GetLevel())
      {
         break;
      }

      if (  tmp->GetLevel() == pc->GetLevel()
         && (  tmp->IsSemicolon()
            || tmp->IsBraceClose()))
      {
         after_end = true;
      }

      if (  (  tmp->Is(E_Token::CT_FUNC_PROTO)
            || (  tmp->Is(E_Token::CT_FUNC_DEF)
               && options::align_single_line_func())
            || (  after_end
               && tmp->TestFlags(PCF_VAR_1ST)))
         && tmp->GetLevel() == pc->GetLevel()
         && tmp->GetBraceLevel() == pc->GetBraceLevel())
      {
         return(true);
      }
   }

   return(false);
}


void align_func_proto(size_t span)
{
   LOG_FUNC_ENTRY();

   size_t myspan   = span;
   size_t mythresh = 0;

   log_rule_B("align_func_proto_gap");
   size_t mygap = options::align_func_proto_gap();

   log_rule_B("align_func_proto_thresh");
   mythresh = options::align_func_proto_thresh();

   // Line skip configuration (resolve -1 to global value)
   log_rule_B("align_func_proto_span_num_empty_lines");
   log_rule_B("align_func_proto_span_num_pp_lines");
   log_rule_B("align_func_proto_span_num_cmt_lines");
   LineSkipConfig myskip_cfg = resolve_span_num_config(
      options::align_func_proto_span_num_empty_lines(),
      options::align_func_proto_span_num_pp_lines(),
      options::align_func_proto_span_num_cmt_lines());

   // Issue #2771
   // we align token-1 and token-2 if:
   //   token-1->GetLevel() == token-2->GetLevel()
   //   and
   //   token-1->GetBraceLevel() == token-2->GetBraceLevel()
   // we don't check if token-1 and token-2 are in the same block

   log_rule_B("align_func_proto_star_style");
   size_t mystar_style = options::align_func_proto_star_style();

   log_rule_B("align_func_proto_amp_style");
   size_t myamp_style = options::align_func_proto_amp_style();


   size_t     num_of_column     = 1;
   size_t     num_of_row        = 1;
   AlignStack *stack_init_value = nullptr;


   // Issue #2984
   std::vector<std::vector<AlignStack *> >   many_as;
   // Issue #2771
   std::vector<std::vector<AlignStack *> >   many_as_brace;
   // Line skip budgets per (level, brace_level)
   std::vector<std::vector<LineSkipConfig> > many_skips;

   // init the vector ...
   many_as.resize(num_of_column, std::vector<AlignStack *>(num_of_row, stack_init_value));
   many_as_brace.resize(num_of_column, std::vector<AlignStack *>(num_of_row, stack_init_value));
   many_skips.resize(num_of_column, std::vector<LineSkipConfig>(num_of_row, myskip_cfg));

   log_rule_B("align_single_line_brace_gap");
   size_t mybr_gap = options::align_single_line_brace_gap();


   bool  look_bro = false;
   Chunk *toadd;

   for (Chunk *pc = Chunk::GetHead(); pc->IsNotNullChunk(); pc = pc->GetNext())
   {
      char copy[1000];
      LOG_FMT(LAS, "%s(%d): orig line %zu, orig col %zu, text '%s', type %s, level %zu, brace level %zu\n",
              __func__, __LINE__, pc->GetOrigLine(), pc->GetOrigCol(), pc->ElidedText(copy),
              get_token_name(pc->GetType()), pc->GetLevel(), pc->GetBraceLevel());

      // make the vector larger if necessary
      if (  pc->GetLevel() >= num_of_column                             // Issue #2960
         || pc->GetBraceLevel() >= num_of_row)
      {
         // never make it smaller: the stacks already there would be lost
         // without being flushed
         num_of_column = std::max(num_of_column, pc->GetLevel() + 1);
         num_of_row    = std::max(num_of_row, pc->GetBraceLevel() + 1);

         many_as.resize(num_of_column);
         many_as_brace.resize(num_of_column);
         many_skips.resize(num_of_column);

         for (size_t i = 0; i < num_of_column; ++i)
         {
            many_as[i].resize(num_of_row);
            many_as_brace[i].resize(num_of_row);
            many_skips[i].resize(num_of_row, myskip_cfg);
         }
      }

      if (  pc->IsNewline()
         && (  !options::align_func_proto_span_ignore_cont_lines()
            || !pc->GetNextNnl()->TestFlags(PCF_CONT_LINE))  // Issue #4131
         && (  !pc->TestFlags(PCF_IN_FCN_CALL)               // Issue #2831
            || pc->GetLevel() <= pc->GetBraceLevel()))       // not in the parenthesis
      {
         look_bro = false;
         AlignStack *stack_at_l_bl = many_as.at(pc->GetLevel()).at(pc->GetBraceLevel());

         if (stack_at_l_bl == nullptr)
         {
            // get a Stack
            stack_at_l_bl = new AlignStack();
            // start it
            stack_at_l_bl->Start(myspan, mythresh);
            stack_at_l_bl->m_gap        = mygap;
            stack_at_l_bl->m_star_style = static_cast<AlignStack::StarStyle>(mystar_style);
            stack_at_l_bl->m_amp_style  = static_cast<AlignStack::StarStyle>(myamp_style);
            // store
            many_as.at(pc->GetLevel()).at(pc->GetBraceLevel()) = stack_at_l_bl;
         }
         stack_at_l_bl->Debug();

         // Get filtered newline count once for current level/brace_level
         // This modifies the budget which is shared across all stacks at this level
         LineSkipConfig &current_budget = many_skips.at(pc->GetLevel()).at(pc->GetBraceLevel());
         const size_t   nl_cnt          = pc->GetNlCountFiltered(current_budget);

         // Apply (filtered) number of newlines, if any left, to all existing stacks
         for (size_t idx = 0; (nl_cnt > 0) && (idx < num_of_column); idx++)
         {
            for (size_t idx_brace = 0; idx_brace < num_of_row; idx_brace++)
            {
               stack_at_l_bl = many_as.at(idx).at(idx_brace);

               if (stack_at_l_bl != nullptr)
               {
                  stack_at_l_bl->NewLines(nl_cnt);
               }
            }
         }

         AlignStack *stack_at_l_bl_brace = many_as_brace.at(pc->GetLevel()).at(pc->GetBraceLevel());

         if (stack_at_l_bl_brace == nullptr)
         {
            // get a Stack
            stack_at_l_bl_brace = new AlignStack();
            // start it
            stack_at_l_bl_brace->Start(myspan, mythresh);
            stack_at_l_bl_brace->m_gap = mybr_gap;
            // store
            many_as_brace.at(pc->GetLevel()).at(pc->GetBraceLevel()) = stack_at_l_bl_brace;
         }
         stack_at_l_bl_brace->Debug();
         stack_at_l_bl_brace->NewLines(nl_cnt);
      }
      else if (  (  pc->Is(E_Token::CT_FUNC_PROTO)
                 || (  pc->Is(E_Token::CT_FUNC_DEF)
                    && options::align_single_line_func()))
              && !is_after_decl_on_line(pc))
      {
         log_rule_B("align_single_line_func");
         log_rule_B("align_on_operator");

         if (  pc->GetParentType() == E_Token::CT_OPERATOR
            && options::align_on_operator())
         {
            toadd = pc->GetPrevNcNnl();
         }
         else
         {
            toadd = pc;
         }
         Chunk *tmp = step_back_over_member(toadd);
         LOG_FMT(LAS, "%s(%d): 'tmp' text is '%s', orig line is %zu, orig col is %zu, level is %zu, brace level is %zu\n",
                 __func__, __LINE__, tmp->GetLogText(), tmp->GetOrigLine(), tmp->GetOrigCol(),
                 tmp->GetLevel(), tmp->GetBraceLevel());
         // test the Stack
         AlignStack *stack_at_l_bl = many_as.at(pc->GetLevel()).at(pc->GetBraceLevel());

         if (stack_at_l_bl == nullptr)
         {
            // get a Stack
            stack_at_l_bl = new AlignStack();
            // start it
            stack_at_l_bl->Start(myspan, mythresh);
            stack_at_l_bl->m_gap        = mygap;
            stack_at_l_bl->m_star_style = static_cast<AlignStack::StarStyle>(mystar_style);
            stack_at_l_bl->m_amp_style  = static_cast<AlignStack::StarStyle>(myamp_style);
            // store
            many_as.at(pc->GetLevel()).at(pc->GetBraceLevel()) = stack_at_l_bl;
         }
         stack_at_l_bl->Add(tmp);
         // Reset budget for next prototype transition at this (level, brace_level)
         many_skips.at(pc->GetLevel()).at(pc->GetBraceLevel()) = myskip_cfg;
         stack_at_l_bl->Debug();
         log_rule_B("align_single_line_brace");
         look_bro = (pc->Is(E_Token::CT_FUNC_DEF))
                    && options::align_single_line_brace();
      }
      else if (  look_bro
              && pc->Is(E_Token::CT_BRACE_OPEN)
              && pc->TestFlags(PCF_ONE_LINER))
      {
         AlignStack *stack_at_l_bl_brace = many_as_brace.at(pc->GetLevel()).at(pc->GetBraceLevel());

         if (stack_at_l_bl_brace == nullptr)
         {
            stack_at_l_bl_brace = new AlignStack();
            stack_at_l_bl_brace->Start(myspan, mythresh);
            stack_at_l_bl_brace->m_gap                               = mybr_gap;
            many_as_brace.at(pc->GetLevel()).at(pc->GetBraceLevel()) = stack_at_l_bl_brace;
         }
         stack_at_l_bl_brace->Add(pc);
         stack_at_l_bl_brace->Debug();
         look_bro = false;
      }
   }

   LOG_FMT(LAS, "%s(%d):  as\n", __func__, __LINE__);

   // purge
   for (size_t idx = 0; idx < num_of_column; idx++)
   {
      for (size_t idx_brace = 0; idx_brace < num_of_row; idx_brace++)
      {
         AlignStack *stack_at_l_bl = many_as.at(idx).at(idx_brace);

         if (stack_at_l_bl != nullptr)
         {
            stack_at_l_bl->End();
            delete stack_at_l_bl;
            stack_at_l_bl = nullptr;
         }
         AlignStack *stack_at_l_bl_brace = many_as_brace.at(idx).at(idx_brace);

         if (stack_at_l_bl_brace != nullptr)
         {
            stack_at_l_bl_brace->End();
            delete stack_at_l_bl_brace;
            stack_at_l_bl_brace = nullptr;
         }
      }
   }
} // align_func_proto
