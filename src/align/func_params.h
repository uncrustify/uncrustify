/**
 * @file func_params.h
 *
 * @author  Guy Maurel
 * @author  Ben Gardner
 * @license GPL v2+
 */

#ifndef ALIGN_FUNC_PARAMS_H_INCLUDED
#define ALIGN_FUNC_PARAMS_H_INCLUDED

class Chunk;

//! Whether pc is the open parenthesis of a prototype handled by align_func_params()
bool is_func_params_paren(const Chunk *pc);

void align_func_params();
Chunk *align_func_param(Chunk *start);

#endif /* ALIGN_FUNC_PARAMS_H_INCLUDED */
