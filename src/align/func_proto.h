/**
 * @file func_proto.h
 *
 * @author  Guy Maurel
 * @author  Ben Gardner
 * @license GPL v2+
 */

#ifndef ALIGN_FUNC_PROTO_H_INCLUDED
#define ALIGN_FUNC_PROTO_H_INCLUDED

#include <cstddef>      // to get size_t

class Chunk;

//! Aligns all function prototypes in the file.
void align_func_proto(size_t span);


/**
 * Whether 'paren' is an open parenthesis aligned by align_func_proto_paren:
 * the one of a function prototype, constructor or destructor, or of a
 * function definition with align_single_line_func. Not aligned: a
 * constructor call that the tokenizer takes for a constructor, a function
 * after another one on the same line, an open parenthesis after a newline
 * (also inside a comment), and the first parameter list of a function with
 * two of them (D templates).
 */
bool func_proto_paren_is_aligned(Chunk *paren);


/**
 * Whether 'brace' is the open brace of a single-line function aligned by
 * align_func_proto_paren with align_single_line_brace: the first function of
 * its line, with align_single_line_func.
 */
bool func_proto_brace_is_aligned(const Chunk *brace);

#endif /* ALIGN_FUNC_PROTO_H_INCLUDED */
