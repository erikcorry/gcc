/* Target definitions for Fructus, a 16-bit retrocomputer instruction set.
   Copyright (C) 2026 Free Software Foundation, Inc.

   This file is part of GCC.

   GCC is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published
   by the Free Software Foundation; either version 3, or (at your
   option) any later version.

   GCC is distributed in the hope that it will be useful, but WITHOUT
   ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
   or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public
   License for more details.

   You should have received a copy of the GNU General Public License
   along with GCC; see the file COPYING3.  If not see
   <http://www.gnu.org/licenses/>.  */

/* The ISA and the calling convention are defined outside GCC, in the fructus
   repository: isa/fructus.toml and isa/abi.s.  This port implements them; where
   the two disagree, those files win.  */

#ifndef GCC_FRUCTUS_H
#define GCC_FRUCTUS_H

/* --------------------------------------------------------------------------
   Driver
   -------------------------------------------------------------------------- */

#undef  STARTFILE_SPEC
#define STARTFILE_SPEC "crt0%O%s"

#undef  ENDFILE_SPEC
#define ENDFILE_SPEC ""

#undef  LIB_SPEC
#define LIB_SPEC "-lc"

#undef  LINK_SPEC
#define LINK_SPEC "%{h*} %{v:-V} %{static:-Bstatic}"

/* --------------------------------------------------------------------------
   Run-time target specification
   -------------------------------------------------------------------------- */

#define TARGET_CPU_CPP_BUILTINS()		\
  do						\
    {						\
      builtin_define_std ("fructus");		\
      builtin_define ("__FRUCTUS__");		\
    }						\
  while (0)

/* --------------------------------------------------------------------------
   Storage layout

   Sixteen-bit words, little endian, and EVERY TYPE OF TWO BYTES OR MORE IS
   ALIGNED TO TWO.  Memory is a word wide, and rtl/cpu.sv moves an aligned
   word in one access and an odd one a byte at a time, a cycle more for every
   word.  The ISA still allows the odd access with no fault, so nothing here
   is about correctness: it is where the data lands.

   So the layout is the conventional one.  A char is aligned to one, and
   short, int, long, float, a pointer and anything holding one of them to
   two - never four, because no access is wider than a word.  Struct fields
   are in declaration order, each padded up to its own alignment, and a
   struct's size is rounded up to the largest alignment among its fields:
   { char a; int b; char c; } is a at 0, b at 2, c at 4, size 6.  A struct of
   chars only is still byte aligned and unpadded.  C++ places a derived class's
   fields in a non-POD base's tail padding, as the Itanium ABI says.  The stack
   is the same: sp is always even and every stack slot is a whole number of
   words.  See isa/abi.s.

   IT WAS PACKED, while an odd word cost nothing.  Once it did, DATA_ALIGNMENT
   below placed globals holding words at even addresses, but that is placement
   only: a short in a struct after a char, or a local after a byte argument on
   the stack, stayed odd.  Only the layout itself could reach those.

   DATA_ALIGNMENT STILL HAS ONE CASE OF ITS OWN: an object of two bytes or
   more made only of chars, such as struct { char a, b; }, whose type is byte
   aligned but which block moves copy by the word.  It goes at an even address,
   at the cost of at most a byte before it.  An array of bytes is left alone,
   since a string is read a byte at a time wherever it is.
   -------------------------------------------------------------------------- */

#define BITS_BIG_ENDIAN  0
#define BYTES_BIG_ENDIAN 0
#define WORDS_BIG_ENDIAN 0

#define UNITS_PER_WORD 2
#define POINTER_SIZE 16
#define Pmode HImode
#define FUNCTION_MODE QImode

#define PARM_BOUNDARY 16
#define STACK_BOUNDARY 16
#define FUNCTION_BOUNDARY 8
#define BIGGEST_ALIGNMENT 16
#define DATA_ALIGNMENT(TYPE, ALIGN) fructus_data_alignment ((TYPE), (ALIGN))
/* A label whose address is taken, with -malign-label-addresses: see
   fructus_label_align.  */
#define LABEL_ALIGN(LABEL) fructus_label_align (LABEL)
#define EMPTY_FIELD_BOUNDARY 8
#define STRUCTURE_SIZE_BOUNDARY 8
#define STRICT_ALIGNMENT 0
#undef  PCC_BITFIELD_TYPE_MATTERS
#define PCC_BITFIELD_TYPE_MATTERS 0
#define MAX_FIXED_MODE_SIZE 64

/* clz of zero is 16; clrsbhi2 relies on it.  */
#define CLZ_DEFINED_VALUE_AT_ZERO(MODE, VALUE) \
  ((MODE) == HImode ? ((VALUE) = 16, 2) : 0)

/* libgcc2 is built with 32-bit words, as msp430 does, so that the "double
   word" routines it provides are the 64-bit ones.  The 16- and 32-bit helpers
   come from libgcc/config/fructus, and lib2bitcountHI.c there defines this
   as 2 before it includes libgcc2.c, to get the 16-bit bit counts: hence
   the #ifndef, without which this would quietly undo that.  */
#ifndef LIBGCC2_UNITS_PER_WORD
#define LIBGCC2_UNITS_PER_WORD 4
#endif

/* --------------------------------------------------------------------------
   Layout of source language data types
   -------------------------------------------------------------------------- */

#define INT_TYPE_SIZE 16
#define SHORT_TYPE_SIZE 16
#define LONG_TYPE_SIZE 32
#define LONG_LONG_TYPE_SIZE 64

/* ld8 zero extends and there is no sign-extending byte load, so an unsigned
   char is the one that loads in one instruction.  */
#define DEFAULT_SIGNED_CHAR 0

#undef  SIZE_TYPE
#define SIZE_TYPE "unsigned int"
#undef  PTRDIFF_TYPE
#define PTRDIFF_TYPE "int"
#undef  WCHAR_TYPE
#define WCHAR_TYPE "int"
#undef  WCHAR_TYPE_SIZE
#define WCHAR_TYPE_SIZE 16

/* --------------------------------------------------------------------------
   Registers

   GCC regno N is machine register rN, and ?fp and ?ap follow at 8 and 9.
   A 32-bit value lives in two consecutive registers LOW HALF FIRST - r0:r1
   is r0 low, r1 high - the same order as little-endian memory, which is also
   the order GCC puts a multi-register value in with WORDS_BIG_ENDIAN clear.
   Every pair, including the unaligned ones the ABI allows (r1:r2), comes out
   that way with no help.

   r5 is an ordinary caller-saved register.  It is the assembler's scratch
   only in the customasm tooling; gas never expands an immediate, so the
   compiler owns the whole file and must itself never print an immediate that
   no form can carry.

   lr is allocatable.  A call clobbers it, so no value lives in it across one,
   and a function that uses it saves it in the prologue exactly as a
   non-leaf function must anyway.  ?fp and ?ap are eliminated, always.  */

#define FRUCTUS_R0   0
#define FRUCTUS_R1   1
#define FRUCTUS_R2   2
#define FRUCTUS_R3   3
#define FRUCTUS_R4   4
#define FRUCTUS_R5   5
#define FRUCTUS_SP   6
#define FRUCTUS_LR   7
#define FRUCTUS_SFP  8
#define FRUCTUS_SAP  9

/* Machine register rN, as a GCC regno, and back.  */
#define FRUCTUS_REGNO(N) (N)

#define FIRST_PSEUDO_REGISTER 10

#define REGISTER_NAMES \
  { "r0", "r1", "r2", "r3", "r4", "r5", "sp", "lr", "?fp", "?ap" }

#define ADDITIONAL_REGISTER_NAMES { { "r7", 7 }, { "r6", 6 } }

#define FIXED_REGISTERS     { 0, 0, 0, 0, 0, 0, 1, 0, 1, 1 }

/* The widest of the three conventions, which is ABI 0: r0-r3, r5 and lr are
   clobbered.  Functions whose signature leaves r2 or r3 unused preserve them
   instead; see fructus_fntype_abi.  */
#define CALL_USED_REGISTERS { 1, 1, 1, 1, 0, 1, 1, 1, 1, 1 }

/* The argument and return registers first, since a value computed into the
   register it leaves in costs no move.  r4 is always callee saved and lr can
   only be used at the price of saving it, so they come last.  */
#define REG_ALLOC_ORDER \
  { FRUCTUS_R0, FRUCTUS_R1, FRUCTUS_R5, FRUCTUS_R2, FRUCTUS_R3, \
    FRUCTUS_R4, FRUCTUS_LR, FRUCTUS_SP, FRUCTUS_SFP, FRUCTUS_SAP }

/* -Os ALLOCATES BY THE BLOCKS' FREQUENCIES AND INHERITS RELOADS, as -O2
   does.  GCC's defaults for size do neither: every block weighs the same,
   so a spill in an inner loop costs no more than one in the prologue, and a
   spilled value is reloaded at every use.  Both assume spills are rare,
   which with seven registers, lr among them, they are not.  In CoreMark's
   matrix multiply at -Os the 32-bit accumulator lived on the stack - 11
   loads and 4 stores a step against -O2's 4 and none, in the same bytes.

   With both, CoreMark at -Os -mmul goes from 0.690 to 0.860 CoreMark/MHz
   and its image from 8578 to 8558 bytes; the C execute torture tests at -Os
   are 0.2% smaller, SOMpp's interpreter 0.6% bigger (100 bytes).
   Inheritance alone is smaller everywhere and costs nothing; the
   frequencies are the speed, and cost the bytes.  Measured with
   tools/profile.mjs in the parent repository.  */
#define REG_FREQ_FLAT_FOR_SIZE 0
#define LRA_INHERIT_FOR_SIZE 1

/* CALL_TARGET_REGS is every register but lr, for the target of `call ra':
   the call writes lr before it jumps, so `call lr' goes to the instruction
   after it.  Only the call patterns ask for it, and REGNO_REG_CLASS still
   answers GENERAL_REGS, as arm's does for its call classes, so that no other
   allocation changes.  */
enum reg_class
{
  NO_REGS,
  CALL_TARGET_REGS,
  GENERAL_REGS,
  ALL_REGS,
  LIM_REG_CLASSES
};

#define N_REG_CLASSES LIM_REG_CLASSES

#define REG_CLASS_NAMES \
  { "NO_REGS", "CALL_TARGET_REGS", "GENERAL_REGS", "ALL_REGS" }

#define REG_CLASS_CONTENTS \
{ { 0x000 },			\
  { 0x37f },			\
  { 0x3ff },			\
  { 0x3ff } }

#define REGNO_REG_CLASS(R) ((R) < FIRST_PSEUDO_REGISTER ? GENERAL_REGS : NO_REGS)

#define BASE_REG_CLASS GENERAL_REGS
/* Any register can index.  `ld rd, [ra, rb]' takes two arbitrary registers and
   adds them unscaled; the form carries no displacement, which is why
   fructus_legitimate_address_p offers it for 8- and 16-bit accesses only.  */
#define INDEX_REG_CLASS GENERAL_REGS

#define FRUCTUS_BASE_REGNO_P(N) ((unsigned) (N) < FIRST_PSEUDO_REGISTER)

/* There is no absolute addressing, so a constant address is always loaded
   into a register - except a zero page one, which fructus_legitimize_address
   may instead turn into [rb, #zp(x)].  memory_address sends a
   CONSTANT_ADDRESS_P straight to force_reg, and break_out_memory_refs pulls
   one out of a sum into a register, so neither a zero page address nor the
   #zp(x) offset made from it may be one: the offset would be separated from
   its base when an index is added to [rb, #zp(x)].  */
#define CONSTANT_ADDRESS_P(X) \
  (CONSTANT_P (X) && GET_CODE (X) != CONST_DOUBLE \
   && !fructus_zp_address_p (X) && !fructus_zp_offset_p (X))

#ifdef REG_OK_STRICT
#define REGNO_OK_FOR_BASE_P(N) \
  (FRUCTUS_BASE_REGNO_P (N) || FRUCTUS_BASE_REGNO_P (reg_renumber[N]))
#else
#define REGNO_OK_FOR_BASE_P(N) \
  ((N) >= FIRST_PSEUDO_REGISTER || FRUCTUS_BASE_REGNO_P (N))
#endif

/* An index register is exactly a base register here - the two halves of an
   indexed address are interchangeable, since the machine just adds them.  */
#define REGNO_OK_FOR_INDEX_P(N) REGNO_OK_FOR_BASE_P (N)

/* --------------------------------------------------------------------------
   The stack and the frame

   sp points at the last thing pushed.  The frame, from the top:

       stack arguments                 <- ?ap: sp on entry
       saved lr and callee-saved regs  push lr, r4, r3 ...
       locals                          <- ?fp, and sp after the prologue

   Nothing else lives below sp but outgoing arguments, which are pushed.  r4
   becomes a real frame pointer only when the frame has a variable size.
   -------------------------------------------------------------------------- */

#define STACK_GROWS_DOWNWARD 1
#define FRAME_GROWS_DOWNWARD 0
#define FIRST_PARM_OFFSET(F) 0
/* A push is a whole number of words, so sp stays even: a byte argument
   takes a word slot, value in the low byte - see pushqi1.  */
#define PUSH_ROUNDING(BYTES) fructus_push_rounding (BYTES)
#define ACCUMULATE_OUTGOING_ARGS 0

#define STACK_POINTER_REGNUM FRUCTUS_SP
#define FRAME_POINTER_REGNUM FRUCTUS_SFP
#define ARG_POINTER_REGNUM FRUCTUS_SAP
#define HARD_FRAME_POINTER_REGNUM FRUCTUS_R4

/* The static chain of a nested function.  r5 carries no argument, so it is
   free at every call.  */
#define STATIC_CHAIN_REGNUM FRUCTUS_R5

#define ELIMINABLE_REGS						\
{ { ARG_POINTER_REGNUM,   STACK_POINTER_REGNUM },		\
  { ARG_POINTER_REGNUM,   HARD_FRAME_POINTER_REGNUM },		\
  { FRAME_POINTER_REGNUM, STACK_POINTER_REGNUM },		\
  { FRAME_POINTER_REGNUM, HARD_FRAME_POINTER_REGNUM } }

#define INITIAL_ELIMINATION_OFFSET(FROM, TO, OFFSET) \
  ((OFFSET) = fructus_initial_elimination_offset ((FROM), (TO)))

/* lr is live at the ret, but only once the epilogue exists to have restored
   it.  Before that, saying so would make it live through the whole function
   and the allocator could never use it.  */
#define EPILOGUE_USES(R) (epilogue_completed && (R) == FRUCTUS_LR)

#define INCOMING_RETURN_ADDR_RTX gen_rtx_REG (Pmode, FRUCTUS_LR)
#define DWARF_FRAME_RETURN_COLUMN DWARF_FRAME_REGNUM (FRUCTUS_LR)

/* The debugger sees the machine's numbering, which is GCC's.  */
#define DEBUGGER_REGNO(N) ((N) < 8 ? (N) : INVALID_REGNUM)

/* --------------------------------------------------------------------------
   Passing arguments

   r0, r1, r2, r3 in that order, then the stack; no pair alignment, no
   splitting, no backfilling, unnamed arguments always on the stack.  See
   isa/abi.s for the reasons.
   -------------------------------------------------------------------------- */

struct fructus_cumulative_args
{
  /* Machine argument registers consumed so far, 0-4.  */
  int nregs;
  /* Set once an argument has gone to the stack; everything after it follows.  */
  bool stack;
  /* No prototype: the call gets the widest convention, ABI 0.  */
  bool full;
  /* Registers the return value occupies, 0-4, or -1 when not yet known.  */
  int ret_regs;
};

#define CUMULATIVE_ARGS struct fructus_cumulative_args

#define INIT_CUMULATIVE_ARGS(CUM, FNTYPE, LIBNAME, FNDECL, N_NAMED_ARGS) \
  fructus_init_cumulative_args (&(CUM), (FNTYPE), VOIDmode)

#define INIT_CUMULATIVE_LIBCALL_ARGS(CUM, MODE, LIBNAME) \
  fructus_init_cumulative_args (&(CUM), NULL_TREE, (MODE))

#define FUNCTION_ARG_REGNO_P(R) ((R) <= FRUCTUS_R3)

/* An aggregate comes back in registers when its fields fit in four of them,
   which is TARGET_RETURN_IN_MEMORY's business.  GCC's default is to return
   every aggregate through memory before asking, which is the older PCC
   convention and not this ABI's.  */
#define DEFAULT_PCC_STRUCT_RETURN 0

/* --------------------------------------------------------------------------
   Addressing
   -------------------------------------------------------------------------- */

#define MAX_REGS_PER_ADDRESS 1

#define MOVE_MAX 2
#define SLOW_BYTE_ACCESS 0

/* ld8 and pop8 zero extend.  */
#define LOAD_EXTEND_OP(MODE) ZERO_EXTEND

#define CASE_VECTOR_MODE HImode

#define STORE_FLAG_VALUE 1

/* Every shift reads only the bits its mode's width needs: the machine's
   16-bit shifts the low four bits of the count, and the 32- and 64-bit
   helpers in lib1funcs.S the low five and six.  So an `and' that masks a
   count to the width can be dropped.  There are no bit-field instructions
   with a variable position for this to mislead - the bit tests take a
   constant - and no QImode shift, which would need three bits and not
   four.  */
#define SHIFT_COUNT_TRUNCATED 1

/* --------------------------------------------------------------------------
   Costs
   -------------------------------------------------------------------------- */

/* 1, FOR SPEED AS WELL AS SIZE, BY MEASUREMENT.  A branch costs a cycle
   falling through and four taken, where an ALU instruction costs one, which
   argues for 2 or 3 when optimizing for speed.  Measured at -O2 on the
   fructus repository's C tests and tests/bench, 2 and 3 both made div32.c 2.1%
   slower and 28 bytes larger and moved nothing else: the straight-line code
   they buy - iseq and a mask, an or - is longer than the branch it
   replaces.  And under -Os it must be 1 whatever SPEED_P says, because
   folding `a || b' asks with the function's speed before -Os has been
   applied to it, and made isspace in crt/libc.c larger.  */
#define BRANCH_COST(SPEED_P, PREDICTABLE_P) 1
#define NO_FUNCTION_CSE 1

/* --------------------------------------------------------------------------
   Assembler output
   -------------------------------------------------------------------------- */

#define ASM_COMMENT_START ";"
#define ASM_APP_ON "#APP\n"
#define ASM_APP_OFF "#NO_APP\n"

#define TEXT_SECTION_ASM_OP "\t.text"
#define DATA_SECTION_ASM_OP "\t.data"
#define BSS_SECTION_ASM_OP  "\t.section\t.bss"

#undef  GLOBAL_ASM_OP
#define GLOBAL_ASM_OP "\t.globl\t"

#define ASM_OUTPUT_ALIGN(STREAM, POWER) \
  fprintf ((STREAM), "\t.p2align\t%d\n", (POWER))

#define ASM_OUTPUT_ADDR_VEC_ELT(STREAM, VALUE) \
  fprintf ((STREAM), "\t.short\t.L%d\n", (VALUE))

#define ASM_OUTPUT_ADDR_DIFF_ELT(STREAM, BODY, VALUE, REL) \
  fprintf ((STREAM), "\t.short\t.L%d-.L%d\n", (VALUE), (REL))

#define JUMP_TABLES_IN_TEXT_SECTION 0

/* --------------------------------------------------------------------------
   Miscellaneous
   -------------------------------------------------------------------------- */

#define FUNCTION_PROFILER(FILE, LABELNO) \
  sorry ("profiling is not supported on fructus")

/* Nested functions whose address is taken need a trampoline, which is not
   written yet; the default TARGET_TRAMPOLINE_INIT reports that.  */
#define TRAMPOLINE_SIZE 8
#define TRAMPOLINE_ALIGNMENT 8

#define HAS_LONG_UNCOND_BRANCH true
#define HAS_LONG_COND_BRANCH false

#endif /* GCC_FRUCTUS_H */
