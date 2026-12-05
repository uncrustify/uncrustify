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

#include <map>
#include <memory>

constexpr static auto LCURRENT = LALPROTO;


using namespace uncrustify;


//! How to start a new AlignStack.
struct FuncProtoStackConfig
{
   size_t                span;
   int                   thresh;
   size_t                gap;
   AlignStack::StarStyle star_style;
   AlignStack::StarStyle amp_style;
};


//! What is kept for one (level, brace level).
struct FuncProtoLevelState
{
   explicit FuncProtoLevelState(const LineSkipConfig &skip_cfg)
      : budget(skip_cfg)
   {
   }

   std::unique_ptr<AlignStack> names;  //! the function names
   std::unique_ptr<AlignStack> braces; //! the open braces of single-line functions (Issue #2771)
   LineSkipConfig              budget; //! the line skip budget
};


//! Returns the stack, starts it if it was not started.
static AlignStack &get_or_start_stack(std::unique_ptr<AlignStack> &stack, const FuncProtoStackConfig &config)
{
   if (!stack)
   {
      stack = std::make_unique<AlignStack>();
      stack->Start(config.span, config.thresh);
      stack->m_gap        = config.gap;
      stack->m_star_style = config.star_style;
      stack->m_amp_style  = config.amp_style;
   }
   return(*stack);
}


//! Applies the newlines to the stack, if it was started (on its first item).
static void new_lines(std::unique_ptr<AlignStack> &stack, size_t cnt)
{
   if (stack)
   {
      stack->NewLines(cnt);
   }
}


//! Ends the stack, if it was started.
static void end_stack(std::unique_ptr<AlignStack> &stack)
{
   if (stack)
   {
      stack->End();
      stack.reset();
   }
}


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

   log_rule_B("align_func_proto_thresh");
   const int mythresh = options::align_func_proto_thresh();

   log_rule_B("align_func_proto_gap");
   log_rule_B("align_func_proto_star_style");
   log_rule_B("align_func_proto_amp_style");
   const FuncProtoStackConfig names_config
   {
      span,
      mythresh,
      options::align_func_proto_gap(),
      static_cast<AlignStack::StarStyle>(options::align_func_proto_star_style()),
      static_cast<AlignStack::StarStyle>(options::align_func_proto_amp_style()),
   };

   log_rule_B("align_single_line_brace_gap");
   const FuncProtoStackConfig braces_config
   {
      span,
      mythresh,
      options::align_single_line_brace_gap(),
      AlignStack::SS_IGNORE,
      AlignStack::SS_IGNORE,
   };

   // Line skip configuration (resolve -1 to global value)
   log_rule_B("align_func_proto_span_num_empty_lines");
   log_rule_B("align_func_proto_span_num_pp_lines");
   log_rule_B("align_func_proto_span_num_cmt_lines");
   const LineSkipConfig myskip_cfg = resolve_span_num_config(
      options::align_func_proto_span_num_empty_lines(),
      options::align_func_proto_span_num_pp_lines(),
      options::align_func_proto_span_num_cmt_lines());

   // Issue #2771
   // we align token-1 and token-2 if:
   //   token-1->GetLevel() == token-2->GetLevel()
   //   and
   //   token-1->GetBraceLevel() == token-2->GetBraceLevel()
   // we don't check if token-1 and token-2 are in the same block

   // Issue #2984: the states per (level, brace level), created on demand
   std::map<std::pair<size_t, size_t>, FuncProtoLevelState> states;
   bool                                                     look_bro = false;
   Chunk                                                    *toadd;

   for (Chunk *pc = Chunk::GetHead(); pc->IsNotNullChunk(); pc = pc->GetNext())
   {
      char copy[1000];
      LOG_FMT(LAS, "%s(%d): orig line %zu, orig col %zu, text '%s', type %s, level %zu, brace level %zu\n",
              __func__, __LINE__, pc->GetOrigLine(), pc->GetOrigCol(), pc->ElidedText(copy),
              get_token_name(pc->GetType()), pc->GetLevel(), pc->GetBraceLevel());

      // make the map larger if necessary (Issue #2960)
      FuncProtoLevelState &state = states.try_emplace({ pc->GetLevel(), pc->GetBraceLevel() }, myskip_cfg).first->second;

      if (  pc->IsNewline()
         && (  !options::align_func_proto_span_ignore_cont_lines()
            || !pc->GetNextNnl()->TestFlags(PCF_CONT_LINE))  // Issue #4131
         && (  !pc->TestFlags(PCF_IN_FCN_CALL)               // Issue #2831
            || pc->GetLevel() <= pc->GetBraceLevel()))       // not in the parenthesis
      {
         look_bro = false;

         // Get filtered newline count once for current level/brace_level
         // This modifies the budget which is shared across all stacks at this level
         const size_t nl_cnt = pc->GetNlCountFiltered(state.budget);

         // Apply (filtered) number of newlines, if any left, to all existing stacks
         if (nl_cnt > 0)
         {
            for (auto &entry : states)
            {
               new_lines(entry.second.names, nl_cnt);
            }
         }
         new_lines(state.braces, nl_cnt);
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
         AlignStack &stack = get_or_start_stack(state.names, names_config);
         stack.Add(tmp);
         stack.Debug();
         // Reset budget for next prototype transition at this (level, brace_level)
         state.budget = myskip_cfg;
         log_rule_B("align_single_line_brace");
         look_bro = (pc->Is(E_Token::CT_FUNC_DEF))
                    && options::align_single_line_brace();
      }
      else if (  look_bro
              && pc->Is(E_Token::CT_BRACE_OPEN)
              && pc->TestFlags(PCF_ONE_LINER))
      {
         AlignStack &stack = get_or_start_stack(state.braces, braces_config);
         stack.Add(pc);
         stack.Debug();
         look_bro = false;
      }
   }

   LOG_FMT(LAS, "%s(%d):  as\n", __func__, __LINE__);

   // purge
   for (auto &entry : states)
   {
      end_stack(entry.second.names);
      end_stack(entry.second.braces);
   }
} // align_func_proto
