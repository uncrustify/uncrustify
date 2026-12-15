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
   bool                  ref_prev;
};


//! What is aligned during one pass over the chunks.
struct FuncProtoPass
{
   bool names;  //! the function names
   bool parens; //! the open parenthesis (align_func_proto_paren)
   bool braces; //! the open braces of single-line functions
};

//! The passes over the chunks.
constexpr FuncProtoPass NAMES_AND_BRACES = { true, false, true };
constexpr FuncProtoPass NAMES_ONLY       = { true, false, false };
constexpr FuncProtoPass PARENS_ONLY      = { false, true, false };
constexpr FuncProtoPass BRACES_ONLY      = { false, false, true };


//! How the constructors and destructors are aligned, in the order of the
//! values of align_func_proto_paren_ctor.
enum class CtorAlign
{
   SEPARATE,       //! in their own groups
   WITH_FUNCTIONS, //! in the groups of the other functions
   NONE,           //! not aligned
};


//! Returns how the constructors and destructors are aligned.
static CtorAlign get_ctor_align()
{
   log_rule_B("align_func_proto_paren");
   log_rule_B("align_func_proto_paren_ctor");

   if (!options::align_func_proto_paren())
   {
      return(CtorAlign::NONE);
   }
   return(static_cast<CtorAlign>(options::align_func_proto_paren_ctor()));
}


/**
 * What is kept for one (level, brace level).
 *
 * By default, the constructors and destructors have their own groups, with
 * their own line skip budget: they have no return type, so their names are
 * not aligned.
 */
struct FuncProtoLevelState
{
   explicit FuncProtoLevelState(const LineSkipConfig &skip_cfg)
      : budget(skip_cfg)
      , ctor_budget(skip_cfg)
   {
   }

   std::unique_ptr<AlignStack> names;       //! the function names
   std::unique_ptr<AlignStack> parens;      //! the open parenthesis of the functions
   std::unique_ptr<AlignStack> braces;      //! the open braces of single-line functions (Issue #2771)
   std::unique_ptr<AlignStack> ctor_parens; //! the open parenthesis of the constructors
   std::unique_ptr<AlignStack> ctor_braces; //! the open braces of single-line constructors
   LineSkipConfig              budget;      //! the line skip budget of the functions
   LineSkipConfig              ctor_budget; //! the line skip budget of the constructors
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
      stack->m_ref_prev   = config.ref_prev;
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


//! Whether there is no newline from 'first' to 'last', comments included.
static bool is_on_one_line(const Chunk *first, const Chunk *last)
{
   for (const Chunk *tmp = first; tmp->IsNotNullChunk(); tmp = tmp->GetNext())
   {
      if (  tmp->IsNewline()
         || tmp->GetNlCount() > 0)
      {
         return(false);
      }

      if (tmp == last)
      {
         return(true);
      }
   }

   return(false);
}


/**
 * Returns the open parenthesis following the function name 'func', after its
 * template arguments if any, or the null chunk if there is none.
 */
static Chunk *get_func_paren(Chunk *func)
{
   Chunk *paren = func->GetNextNc();

   // skip the template arguments, i.e. 'foo<T>('
   if (paren->Is(E_Token::CT_ANGLE_OPEN))
   {
      paren = paren->GetClosingParen()->GetNextNc();
   }

   if (  paren->IsNot(E_Token::CT_FPAREN_OPEN)
      || paren->GetLevel() != func->GetLevel())
   {
      return(Chunk::NullChunkPtr);
   }
   return(paren);
}


/**
 * Whether 'prev', the chunk before a constructor or destructor name, can be
 * the start of its declaration (or the end of what comes before a declaration).
 */
static bool can_precede_ctor_declaration(const Chunk *prev, const Chunk *name)
{
   if (  prev->IsNullChunk()
      || (  prev->TestFlags(PCF_IN_PREPROC)
         && !name->TestFlags(PCF_IN_PREPROC)))
   {
      return(true);
   }

   switch (prev->GetType())
   {
   case E_Token::CT_SEMICOLON:
   case E_Token::CT_BRACE_OPEN:
   case E_Token::CT_BRACE_CLOSE:
   case E_Token::CT_VBRACE_OPEN:
   case E_Token::CT_VBRACE_CLOSE:
   case E_Token::CT_ACCESS_COLON:
   case E_Token::CT_QUALIFIER:      // explicit, inline, virtual, ...
   case E_Token::CT_CONSTEXPR:
   case E_Token::CT_FRIEND:
   case E_Token::CT_DESTRUCTOR:     // '~'
   case E_Token::CT_DC_MEMBER:      // 'A::A'
   case E_Token::CT_ANGLE_CLOSE:    // 'template <class T>'
   case E_Token::CT_ATTRIBUTE:
   case E_Token::CT_SQUARE_CLOSE:   // '[[nodiscard]]'
   case E_Token::CT_TYPE:           // a macro, as 'DLL_API'
   case E_Token::CT_WORD:
   case E_Token::CT_MACRO:
      return(true);

   case E_Token::CT_PAREN_CLOSE:    // '__declspec(dllexport)'
   case E_Token::CT_FPAREN_CLOSE:
      return(  prev->GetParentType() == E_Token::CT_DECLSPEC
            || prev->GetParentType() == E_Token::CT_ATTRIBUTE);

   default:
      return(false);
   }
}


/**
 * Whether 'name' is a call of a constructor, not its declaration, which the
 * tokenizer can also mark as CT_FUNC_CLASS_PROTO or CT_FUNC_CLASS_DEF, as
 * 'B()' in 'B(int a) : B() {}', 'Point(0)' in 'Point origin = Point(0);' or
 * 'Duration(1)' in 'neg = -Duration(1);'.
 */
static bool is_ctor_call(const Chunk *name)
{
   return(!can_precede_ctor_declaration(name->GetPrevNcNnl(), name));
}


//! Whether 'pc' is the name of a constructor or destructor prototype or definition.
static bool is_ctor_name(const Chunk *pc)
{
   if (pc->Is(E_Token::CT_FUNC_CLASS_PROTO))
   {
      return(!is_ctor_call(pc));
   }

   if (pc->IsNot(E_Token::CT_FUNC_CLASS_DEF))
   {
      return(false);
   }
   log_rule_B("align_single_line_func");
   return(  options::align_single_line_func()
         && !is_ctor_call(pc));
}


//! Whether 'pc' is the name of a function aligned by align_func_proto.
static bool is_func_name(const Chunk *pc)
{
   if (pc->Is(E_Token::CT_FUNC_PROTO))
   {
      return(true);
   }

   if (pc->IsNot(E_Token::CT_FUNC_DEF))
   {
      return(false);
   }
   log_rule_B("align_single_line_func");
   return(options::align_single_line_func());
}


/**
 * Whether the newline 'nl' is inside parentheses (or template angle
 * brackets), judged from the last token before it: the newlines and comments
 * added by uncrustify (nl_func_decl_start, cmt_insert_func_header, ...) do not
 * get the level and brace level that the tokenizer gives them on the next run.
 */
static bool is_newline_in_parens(const Chunk *nl)
{
   const Chunk *prev = nl->GetPrevNcNnl();

   return(  prev->IsParenOpen()
         || prev->GetLevel() > prev->GetBraceLevel());
}


//! Whether the newline 'nl' counts for the span.
static bool is_newline_counted(const Chunk *nl, bool with_parens)
{
   if (  options::align_func_proto_span_ignore_cont_lines()
      && nl->GetNextNnl()->TestFlags(PCF_CONT_LINE))     // Issue #4131
   {
      return(false);
   }

   if (with_parens)
   {
      // With align_func_proto_paren, no newline inside parentheses counts:
      // the tokenizer flags the ones of a constructor parameter list as in
      // a function call, but not a newline added there by
      // nl_func_decl_start, which would then change the groups on the next
      // run.
      return(!is_newline_in_parens(nl));
   }
   return(  !nl->TestFlags(PCF_IN_FCN_CALL)              // Issue #2831
         || nl->GetLevel() <= nl->GetBraceLevel());      // not in the parenthesis
}


/**
 * Whether 'pc' follows another function name or a variable definition on its
 * line, at the same level and brace level: aligning both names on the same
 * line would glue the second one to its return type ('int g(); inthh();'),
 * or move it further on each run with align_var_def ('int x; long yy();').
 * Only the first function of a line is aligned. With
 * align_func_proto_paren=true, the constructors and destructors count too,
 * whatever align_func_proto_paren_ctor is: the line is then stable.
 * A newline at a deeper level than 'pc', as in a parameter list or in a
 * function body, does not end the line.
 */
static bool is_after_decl_on_line(Chunk const *pc)
{
   log_rule_B("align_func_proto_paren");
   const bool with_ctors = options::align_func_proto_paren();
   // whether a statement ends between 'tmp' and 'pc': the tokenizer can also
   // mark the return type of a prototype as a variable definition, as
   // 'string' in 'static std::string&& get();'
   bool after_end = false;

   for (const Chunk *tmp = pc->GetPrev(); tmp->IsNotNullChunk(); tmp = tmp->GetPrev())
   {
      if (  tmp->IsNewline()
         && tmp->GetLevel() <= pc->GetLevel()
         && !(  with_ctors
             && is_newline_in_parens(tmp)))
      {
         break;
      }

      if (  tmp->GetLevel() == pc->GetLevel()
         && (  tmp->IsSemicolon()
            || tmp->IsBraceClose()))
      {
         after_end = true;
      }

      if (  tmp->GetLevel() == pc->GetLevel()
         && tmp->GetBraceLevel() == pc->GetBraceLevel()
         && (  is_func_name(tmp)
            || (  after_end
               && tmp->TestFlags(PCF_VAR_1ST))
            || (  with_ctors
               && is_ctor_name(tmp))))
      {
         return(true);
      }
   }

   return(false);
}


/**
 * Does one pass over the chunks.
 *
 * When align_func_proto_paren=true, the names, the open parenthesis and the
 * open braces are aligned in separate passes: aligning the names moves the
 * parenthesis and aligning the parenthesis moves the braces, so each kind of
 * stack is flushed only when the columns of the previous kind are final.
 */
static void align_func_proto_pass(size_t span, const FuncProtoPass &pass)
{
   LOG_FUNC_ENTRY();
   LOG_FMT(LAS, "%s(%d): pass: names %d, parens %d, braces %d\n",
           __func__, __LINE__, pass.names, pass.parens, pass.braces);

   log_rule_B("align_func_proto_paren");
   const bool with_parens = options::align_func_proto_paren();
   // The constructors and destructors are only considered when their
   // open parenthesis are aligned.
   const CtorAlign ctor_align     = get_ctor_align();
   const bool      with_ctors     = ctor_align != CtorAlign::NONE;
   const bool      separate_ctors = ctor_align == CtorAlign::SEPARATE;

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
      false,
   };

   log_rule_B("align_func_proto_paren_gap");
   const FuncProtoStackConfig parens_config
   {
      span,
      mythresh,
      options::align_func_proto_paren_gap(),
      AlignStack::SS_IGNORE,
      AlignStack::SS_IGNORE,
      // the open parenthesis follows the name: an operator name such as '*'
      // or '&' must not be taken for a pointer operator
      true,
   };

   log_rule_B("align_single_line_brace_gap");
   const FuncProtoStackConfig braces_config
   {
      span,
      mythresh,
      options::align_single_line_brace_gap(),
      AlignStack::SS_IGNORE,
      AlignStack::SS_IGNORE,
      false,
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
   bool                                                     look_bro      = false;
   bool                                                     look_ctor_bro = false;

   for (Chunk *pc = Chunk::GetHead(); pc->IsNotNullChunk(); pc = pc->GetNext())
   {
      char copy[1000];
      LOG_FMT(LAS, "%s(%d): orig line %zu, orig col %zu, text '%s', type %s, level %zu, brace level %zu\n",
              __func__, __LINE__, pc->GetOrigLine(), pc->GetOrigCol(), pc->ElidedText(copy),
              get_token_name(pc->GetType()), pc->GetLevel(), pc->GetBraceLevel());

      // make the map larger if necessary (Issue #2960)
      FuncProtoLevelState &state = states.try_emplace({ pc->GetLevel(), pc->GetBraceLevel() }, myskip_cfg).first->second;

      if (  pc->IsNewline()
         && is_newline_counted(pc, with_parens))
      {
         look_bro      = false;
         look_ctor_bro = false;

         // Get filtered newline count once for current level/brace_level
         // This modifies the budget which is shared across all stacks at this level
         const size_t nl_cnt = pc->GetNlCountFiltered(state.budget);

         // Apply (filtered) number of newlines, if any left, to all existing stacks
         if (nl_cnt > 0)
         {
            for (auto &entry : states)
            {
               new_lines(entry.second.names, nl_cnt);
               new_lines(entry.second.parens, nl_cnt);
            }
         }
         new_lines(state.braces, nl_cnt);

         if (with_ctors)
         {
            const size_t ctor_nl_cnt = pc->GetNlCountFiltered(state.ctor_budget);

            if (ctor_nl_cnt > 0)
            {
               for (auto &entry : states)
               {
                  new_lines(entry.second.ctor_parens, ctor_nl_cnt);
               }
            }
            new_lines(state.ctor_braces, ctor_nl_cnt);
         }
      }
      else if (  is_func_name(pc)
              && !is_after_decl_on_line(pc))
      {
         if (pass.names)
         {
            log_rule_B("align_on_operator");
            Chunk *toadd = pc;

            if (  pc->GetParentType() == E_Token::CT_OPERATOR
               && options::align_on_operator())
            {
               toadd = pc->GetPrevNcNnl();
            }
            Chunk *tmp = step_back_over_member(toadd);
            LOG_FMT(LAS, "%s(%d): 'tmp' text is '%s', orig line is %zu, orig col is %zu, level is %zu, brace level is %zu\n",
                    __func__, __LINE__, tmp->GetLogText(), tmp->GetOrigLine(), tmp->GetOrigCol(),
                    tmp->GetLevel(), tmp->GetBraceLevel());
            AlignStack &stack = get_or_start_stack(state.names, names_config);
            stack.Add(tmp);
            stack.Debug();
         }
         Chunk *paren = pass.parens ? get_func_paren(pc) : Chunk::NullChunkPtr;

         if (  paren->IsNotNullChunk()
            && func_proto_paren_is_aligned(paren))
         {
            AlignStack &stack = get_or_start_stack(state.parens, parens_config);
            stack.Add(paren);
            stack.Debug();
         }
         // Reset budget for next prototype transition at this (level, brace_level)
         state.budget = myskip_cfg;
         log_rule_B("align_single_line_brace");
         look_bro = pass.braces
                    && pc->Is(E_Token::CT_FUNC_DEF)
                    && options::align_single_line_brace();
      }
      else if (  with_ctors
              && is_ctor_name(pc)
              && !is_after_decl_on_line(pc))
      {
         // Constructors and destructors: in their own groups, only the open
         // parenthesis is aligned; in the groups of the other functions, the
         // name is aligned too
         if (  pass.names
            && !separate_ctors)
         {
            // the '~' of a destructor is aligned with the names
            Chunk      *toadd = pc->GetPrevNc()->Is(E_Token::CT_DESTRUCTOR) ? pc->GetPrevNc() : pc;
            Chunk      *tmp   = step_back_over_member(toadd);
            AlignStack &stack = get_or_start_stack(state.names, names_config);
            stack.Add(tmp);
            stack.Debug();
         }
         Chunk *paren = pass.parens ? get_func_paren(pc) : Chunk::NullChunkPtr;

         if (  paren->IsNotNullChunk()
            && func_proto_paren_is_aligned(paren))
         {
            AlignStack &stack = get_or_start_stack(separate_ctors ? state.ctor_parens : state.parens,
                                                   parens_config);
            stack.Add(paren);
            stack.Debug();
         }
         // Reset budget for next transition at this (level, brace_level)
         (separate_ctors ? state.ctor_budget : state.budget) = myskip_cfg;
         log_rule_B("align_single_line_brace");
         const bool look = pass.braces
                           && pc->Is(E_Token::CT_FUNC_CLASS_DEF)
                           && options::align_single_line_brace();
         (separate_ctors ? look_ctor_bro : look_bro) = look;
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
      else if (  look_ctor_bro
              && pc->Is(E_Token::CT_BRACE_OPEN)
              && pc->TestFlags(PCF_ONE_LINER))
      {
         AlignStack &stack = get_or_start_stack(state.ctor_braces, braces_config);
         stack.Add(pc);
         stack.Debug();
         look_ctor_bro = false;
      }
   }

   LOG_FMT(LAS, "%s(%d):  as\n", __func__, __LINE__);

   // purge
   for (auto &entry : states)
   {
      end_stack(entry.second.names);
      end_stack(entry.second.parens);
      end_stack(entry.second.braces);
      end_stack(entry.second.ctor_parens);
      end_stack(entry.second.ctor_braces);
   }
} // align_func_proto_pass


bool func_proto_paren_is_aligned(Chunk *paren)
{
   if (paren->IsNot(E_Token::CT_FPAREN_OPEN))
   {
      return(false);
   }
   const E_Token parent = paren->GetParentType();

   if (  parent != E_Token::CT_FUNC_PROTO
      && parent != E_Token::CT_FUNC_DEF
      && parent != E_Token::CT_FUNC_CLASS_PROTO
      && parent != E_Token::CT_FUNC_CLASS_DEF)
   {
      return(false);
   }
   log_rule_B("align_func_proto_paren");
   log_rule_B("align_func_proto_span");
   log_rule_B("align_mix_var_proto");

   if (  !options::align_func_proto_paren()
      || options::align_func_proto_span() == 0
      || options::align_mix_var_proto())
   {
      return(false);
   }
   // the function name, before the template arguments if any
   const Chunk *name = paren->GetPrevNc();

   if (name->Is(E_Token::CT_ANGLE_CLOSE))
   {
      name = name->GetOpeningParen()->GetPrevNc();
   }

   if (  !(  is_func_name(name)
          || (  get_ctor_align() != CtorAlign::NONE
             && is_ctor_name(name)))
      || !is_on_one_line(name, paren)
      || is_after_decl_on_line(name))
   {
      return(false);
   }
   // A second parameter list, as in the D template 'T get(T)(int i);', means
   // that this one is not the function parameter list.
   return(!paren->GetClosingParen()->GetNextNc()->IsParenOpen());
} // func_proto_paren_is_aligned


bool func_proto_brace_is_aligned(const Chunk *brace)
{
   if (  brace->IsNot(E_Token::CT_BRACE_OPEN)
      || !brace->TestFlags(PCF_ONE_LINER))
   {
      return(false);
   }
   log_rule_B("align_func_proto_paren");
   log_rule_B("align_func_proto_span");
   log_rule_B("align_mix_var_proto");
   log_rule_B("align_single_line_func");
   log_rule_B("align_single_line_brace");

   if (  !options::align_func_proto_paren()
      || options::align_func_proto_span() == 0
      || options::align_mix_var_proto()
      || !options::align_single_line_func()
      || !options::align_single_line_brace())
   {
      return(false);
   }

   // the name of the function, on the same line (a newline inside the
   // parameter list does not count)
   for (const Chunk *tmp = brace->GetPrev(); tmp->IsNotNullChunk(); tmp = tmp->GetPrev())
   {
      if (tmp->GetLevel() < brace->GetLevel())
      {
         return(false);
      }

      if (  tmp->GetLevel() > brace->GetLevel()
         || (  tmp->IsNewline()
            && is_newline_in_parens(tmp)))
      {
         continue;
      }

      if (  tmp->IsNewline()
         || tmp->IsSemicolon()
         || tmp->IsBraceClose())
      {
         return(false);
      }

      if (  tmp->GetBraceLevel() == brace->GetBraceLevel()
         && (  tmp->Is(E_Token::CT_FUNC_DEF)
            || tmp->Is(E_Token::CT_FUNC_CLASS_DEF)))
      {
         return(  (  is_func_name(tmp)
                  || (  get_ctor_align() != CtorAlign::NONE
                     && is_ctor_name(tmp)))
               && !is_after_decl_on_line(tmp));
      }
   }

   return(false);
} // func_proto_brace_is_aligned


void align_func_proto(size_t span)
{
   LOG_FUNC_ENTRY();

   log_rule_B("align_func_proto_paren");

   if (!options::align_func_proto_paren())
   {
      align_func_proto_pass(span, NAMES_AND_BRACES);
      return;
   }
   align_func_proto_pass(span, NAMES_ONLY);
   align_func_proto_pass(span, PARENS_ONLY);

   log_rule_B("align_single_line_func");
   log_rule_B("align_single_line_brace");

   if (  options::align_single_line_func()
      && options::align_single_line_brace())
   {
      align_func_proto_pass(span, BRACES_ONLY);
   }
} // align_func_proto
