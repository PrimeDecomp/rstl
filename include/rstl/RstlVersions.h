#ifndef _RSTL_VERSIONS_H
#define _RSTL_VERSIONS_H

// Prime 1 GC
#define RSTL_GM8EAB_00 0
#define RSTL_GM8E_00 1
#define RSTL_GM8E_01 2
#define RSTL_GM8E_48 3
#define RSTL_GM8E_02 4
#define RSTL_GM8P_00 5
#define RSTL_GM8J_DD 6
#define RSTL_GM8J_00 7

// Prime 2 GC
#define RSTL_P2ME 10 // v0.160 Echoes Bonus Disc
#define RSTL_D75E 11 // Multi-Game Demo Disc v20
#define RSTL_D84P 12 // EUR Interactive Multi-Game Demo Disc: November 2004
#define RSTL_G2ME 13
#define RSTL_G2MP 14
#define RSTL_G2MJ 15

// Prime 3 Standalone
#define RSTL_G2MEAB 20  // E3 2006 Prototype
#define RSTL_RM3E   21
#define RSTL_RM3P   22
#define RSTL_RM3J   23

// Wii de Asobu
#define RSTL_R3IJ 30
#define RSTL_R32J 31

// Trilogy
#define RSTL_R3ME_00 40
#define RSTL_R3MP_00 41

// Feature macros. Each is 1 when the selected RSTL_VERSION has the behavior and 0 otherwise; the
// sources test these instead of comparing RSTL_VERSION. The evidence for each boundary is in the
// research pages linked from Prime's shared-rstl.md.

// ============================================================================================
// Games and eras
// ============================================================================================

// Metroid Prime, including Wii de Asobu Prime and Prime Trilogy (told apart by the game's PRIME1).
#if defined(PRIME1) || RSTL_VERSION < RSTL_P2ME || RSTL_VERSION == RSTL_R3IJ
#define RSTL_PRIME1 1
#else
#define RSTL_PRIME1 0
#endif
// The GameCube Echoes demo discs.
#define RSTL_ECHOES_DEMO (RSTL_VERSION >= RSTL_P2ME && RSTL_VERSION <= RSTL_D84P)
// Prime on GameCube compares the octree direction with fabs. Wii rounds through CMath::AbsF.
#define RSTL_KYOTO_OCTREE_DOUBLE_ABS (RSTL_VERSION < RSTL_P2ME)
// Every GameCube Echoes build, demos included.
#define RSTL_ECHOES_GC (RSTL_VERSION >= RSTL_P2ME && RSTL_VERSION <= RSTL_G2MJ)
// Every Corruption build before Trilogy, including the GameCube prototype.
#define RSTL_STANDALONE_CORRUPTION (RSTL_VERSION >= RSTL_G2MEAB && RSTL_VERSION <= RSTL_RM3J)
// The Corruption component of Trilogy.
#if defined(PRIME3) && (RSTL_VERSION == RSTL_R3ME_00 || RSTL_VERSION == RSTL_R3MP_00)
#define RSTL_TRILOGY_CORRUPTION 1
#else
#define RSTL_TRILOGY_CORRUPTION 0
#endif
// Metroid Prime 3: Corruption, including its prototype and its component of Trilogy.
#define RSTL_CORRUPTION (RSTL_STANDALONE_CORRUPTION || RSTL_TRILOGY_CORRUPTION)
// Retail Corruption stores a reference to the exported invalid GUID after the area IDs.
// The GameCube prototype initializes a seventh integer ID instead.
#define RSTL_KYOTO_INVALID_GUID_REFERENCE (RSTL_CORRUPTION && RSTL_VERSION != RSTL_G2MEAB)
// CAABox::GetEdgeIndices looks its corners up in a static table and returns a reference (retail
// Corruption and Trilogy); the other builds return the pair from a switch.
#define RSTL_CAABOX_EDGE_TABLE                                                                     \
  ((RSTL_VERSION >= RSTL_RM3E && RSTL_VERSION <= RSTL_RM3J) || RSTL_VERSION >= RSTL_R3ME_00)
// The Echoes component of Trilogy.
#if defined(PRIME2) && RSTL_VERSION >= RSTL_R3ME_00
#define RSTL_TRILOGY_ECHOES 1
#else
#define RSTL_TRILOGY_ECHOES 0
#endif
// Every Echoes build, including the GameCube demos and Wii releases.
#define RSTL_ECHOES (RSTL_ECHOES_GC || RSTL_VERSION == RSTL_R32J || RSTL_TRILOGY_ECHOES)

// ============================================================================================
// rstl: all containers
// ============================================================================================

// Containers and strings derive privately from `Alloc` instead of holding an `Alloc mAllocator`.
#define RSTL_ALLOCATOR_BASE_CLASS (RSTL_VERSION >= RSTL_RM3E)
// Containers allocate through the allocator instance instead of static `Alloc::` calls.
#define RSTL_ALLOCATOR_INSTANCE (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION)
// Stream constructors read element counts with `ReadInt32` instead of `Get(TGetType(0))`.
#define RSTL_STREAM_READ_INT32 (!RSTL_PRIME1)
// Preconditions are the empty `RSTL_PRECONDITION` statements instead of `RS_ASSERT` or no-op stubs.
#define RSTL_PRECONDITION_MACRO (RSTL_VERSION >= RSTL_P2ME)
// Non-const `reserved_vector::operator[]` carries the index precondition.
#define RSTL_INDEX_PRECONDITION RSTL_ECHOES_GC
// `vector::operator[]` carries the index precondition.
#define RSTL_VECTOR_INDEX_PRECONDITION (RSTL_ECHOES_GC || (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J))

// ============================================================================================
// rstl: allocators (rmemory_allocator, locked_cache_allocator, RstlExtras)
// ============================================================================================

// `rmemory_allocator::allocate(int)` is declared only (defined in RstlExtras.cpp), `deallocate`
// skips the null check, and `allocate2` exists.
#define RSTL_ALLOCATOR_EXTERN_ALLOCATE (RSTL_VERSION >= RSTL_P2ME)
// Retail Corruption passes a source position to the array allocation operator.
#define RSTL_ALLOCATOR_SOURCE_POSITION (RSTL_CORRUPTION && RSTL_VERSION != RSTL_G2MEAB)
// Wii Echoes and retail Corruption export the allocation entry point as `global_allocate`.
#define RSTL_ALLOCATOR_GLOBAL_ALLOCATE                                                             \
  (RSTL_ALLOCATOR_SOURCE_POSITION || (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J))
// Allocation calls the out-of-line `rmemory_allocator::allocate(int)` (MWCC only).
#define RSTL_OUTLINED_ALLOCATE (RSTL_VERSION >= RSTL_GM8P_00)
// rstl_allocator.cpp defines `rmemory_allocator::allocate(int)` (GM8E_02 defines it unused).
#define RSTL_EMIT_OUTLINED_ALLOCATE (RSTL_VERSION >= RSTL_GM8E_02)
// The prototype's allocation expression, without Echoes' size local.
#define RSTL_ALLOCATOR_LEGACY_SPELLING (RSTL_CORRUPTION)
// `aligned_allocator::allocate(T*&, int)` calls `CMemory::Alloc` directly; no `allocate(int)`.
#define RSTL_ALIGNED_ALLOCATE_INLINE (RSTL_PRIME1 || RSTL_CORRUPTION)
// `locked_cache_allocator` takes a plain `int` mode instead of `EMode`.
#define RSTL_LOCKED_CACHE_RAW_MODE (RSTL_CORRUPTION)
// The Wii versions keep the `locked_cache_allocator` flags in `uint` bit-fields instead of `bool`.
#define RSTL_LOCKED_CACHE_UINT_FLAGS (RSTL_VERSION >= RSTL_RM3E)

// ============================================================================================
// rstl: construct.hpp and type_traits.hpp
// ============================================================================================

// `construct` and `destroy(T*)` go through `construction_policy` / `destruction_policy`.
#define RSTL_CONSTRUCTION_POLICY (!RSTL_PRIME1)
// `construct`, `destroy` and `destroy_impl` are external `inline` instead of `static inline`.
#define RSTL_EXTERN_CONSTRUCT_FUNCTIONS (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION)
// `construct` also takes a mutable `T&`, and the placement-new policy has no null precondition.
#define RSTL_CONSTRUCT_MUTABLE_OVERLOAD                                                            \
  (RSTL_CORRUPTION || (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J))
// A non-inline declaration before `construct` gives its instantiations weak linkage.
#define RSTL_CONSTRUCT_EXTERN_DECL (RSTL_CORRUPTION)
// Bitwise construction copies a trailing word inline; the Echoes demo discs `memcpy` instead.
#define RSTL_BITWISE_CONSTRUCTION_TAIL_WORD (!RSTL_ECHOES_DEMO)
// Echoes uses a direct int store. The Wii games use it from New Play Control onward.
#define RSTL_DIRECT_INT_CONSTRUCT (RSTL_ECHOES_GC || RSTL_VERSION >= RSTL_R3IJ)
// `construct` extends its direct `int` overload to `uint`, `bool`, `float` and pointers, and
// `reserved_vector_traits` has scalar fill/push fast paths.
#define RSTL_SCALAR_TRAITS (RSTL_VERSION >= RSTL_R32J)
// Arithmetic types and pointers are trivially destructible and copied by assignment.
#define RSTL_TRIVIAL_SCALARS (!RSTL_PRIME1)
// Enums are trivially destructible and copied by assignment without declaring each one.
#define RSTL_TRIVIAL_ENUMS (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J)
// Pointer trivial-destructor traits (the prototype gets them from RSTL_SCALAR_TYPE_TRAITS).
#define RSTL_TRIVIAL_POINTERS                                                                      \
  (RSTL_ECHOES_GC || RSTL_VERSION >= RSTL_R32J)
// `uint` destruction is trivial from the Echoes bonus disc onward.
#define RSTL_TRIVIAL_UINT_DESTRUCTION (RSTL_VERSION >= RSTL_P2ME)
// `float` destruction is trivial (every build except Prime).
#define RSTL_TRIVIAL_FLOAT_DESTRUCTION (!RSTL_PRIME1)
// The pointer specializations follow the primary traits, `is_scalar_type` exists, and `uint`,
// `u64` and `s64` are trivially constructible.
#define RSTL_SCALAR_TYPE_TRAITS (RSTL_CORRUPTION)
// `range_destruction_checks` and the destruction loop that consults it exist.
#define RSTL_RANGE_DESTRUCTION_CHECKS (!RSTL_PRIME1 && !RSTL_CORRUPTION)
// The direct `destroy(T*)` takes a `T* const`.
#define RSTL_DESTROY_CONST_PARAM (!RSTL_ECHOES_GC && !RSTL_STANDALONE_CORRUPTION)
// The direct `destroy(T*)` carries the (empty) null precondition.
#define RSTL_DESTROY_PRECONDITION (RSTL_VERSION < RSTL_GM8P_00)
// `destroy(T*)` and `destroy(begin, end)` forward to `destroy_impl`.
#define RSTL_DESTROY_VIA_IMPL (RSTL_VERSION == RSTL_G2MEAB)
// Some item types destroy raw-pointer ranges by passing each item as a `T* const`.
#define RSTL_DESTROY_CONST_ITEM (RSTL_VERSION == RSTL_G2MEAB)
// A non-inline declaration gives the single-element `destroy_impl` helpers weak linkage.
#define RSTL_DESTROY_IMPL_EXTERN_DECL (RSTL_VERSION == RSTL_G2MEAB)
// `destroy(begin, end)` over iterators tests `begin != end` before looping.
#define RSTL_DESTROY_RANGE_GUARD (RSTL_VERSION >= RSTL_R3IJ)
// `destroy(T*, T*)` is a separate overload over pointer ranges.
#define RSTL_POINTER_RANGE_OVERLOADS (RSTL_VERSION >= RSTL_P2ME)
// Range algorithms check `begin <= end` and `n >= 0`, and `uninitialized_copy` has an unchecked
// pointer overload.
#define RSTL_RANGE_PRECONDITIONS (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION)
// The pointer overload of `uninitialized_copy` also checks `begin <= end`.
#define RSTL_POINTER_COPY_PRECONDITION (RSTL_CORRUPTION)
// `uninitialized_copy` steps `++cur, ++tmp` and `uninitialized_copy_n` pre-increments.
#define RSTL_PREINCREMENT_COPY_LOOPS (RSTL_VERSION >= RSTL_P2ME)
// `uninitialized_copy_n` counts down a `remaining` variable.
#define RSTL_COUNTED_COPY_N_LOOP (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION || RSTL_VERSION >= RSTL_R32J)
// `uninitialized_copy_n` starts with the `n >= 0` precondition.
#define RSTL_COPY_N_PRECONDITION (RSTL_CORRUPTION)
// Counted copies cast to a const source before dispatching to `construct`.
#define RSTL_COPY_N_CONST_SOURCE (!RSTL_CORRUPTION)
// `uninitialized_fill_n` fills through `construct` instead of a placement new.
#define RSTL_FILL_USES_CONSTRUCT (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION)
// `uninitialized_fill_n` has a pointer overload that assigns the elements.
#define RSTL_POINTER_FILL_OVERLOAD (RSTL_VERSION >= RSTL_R3IJ)
// `uninitialized_fill_n` takes builtin values by value and assigns them.
#define RSTL_SCALAR_FILL_HELPERS (RSTL_VERSION >= RSTL_R3IJ)
// `char` and `signed char` fill values are passed by value, and `unsigned char` is constructed by
// value.
#define RSTL_BYTE_FILL_VALUE (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_G2MEAB)
// PAL and Japanese GameCube Prime place each fill value directly at the iterator.
#define RSTL_FILL_DIRECT_PLACEMENT (RSTL_VERSION >= RSTL_GM8P_00 && RSTL_VERSION < RSTL_P2ME)
// `uninitialized_fill_n` advances `dest` itself.
#define RSTL_COUNTED_FILL_LOOPS (RSTL_VERSION >= RSTL_R3ME_00)
// Container fills, `resize`, `assign` and `push_back_unsafe` take builtin values and pointers by
// value.
#define RSTL_SCALAR_FILL_BY_VALUE (RSTL_VERSION >= RSTL_G2MEAB)
// Fixed-capacity containers take signed long fill values by const reference.
#define RSTL_RESERVED_VECTOR_LONG_FILL_BY_REFERENCE (RSTL_CORRUPTION)
// Single-element vector insertion takes builtin values and pointers by value.
#define RSTL_VECTOR_INSERT_SCALAR_BY_VALUE (RSTL_CORRUPTION)

// ============================================================================================
// rstl: pair, auto_ptr, single_ptr, rc_ptr, ownership_transfer, copy_object
// ============================================================================================

// Pairs (except of auto_ptr or rc_ptr) are copied without the policy's precondition statement.
#define RSTL_PAIR_CONSTRUCTION_POLICY (RSTL_CONSTRUCTION_POLICY && !RSTL_CONSTRUCT_MUTABLE_OVERLOAD)
// Copy an optional `pair< int, float >` with placement construction.
#define RSTL_OPTIONAL_PAIR_INT_FLOAT_PLACEMENT_COPY RSTL_CORRUPTION
// `pair` also accepts a mutable second argument by reference.
#define RSTL_PAIR_MUTABLE_SECOND (!RSTL_PRIME1)
// The `auto_ptr` pointer constructor defaults to null.
#define RSTL_AUTO_PTR_CONSTRUCT_NULL (RSTL_CORRUPTION)
// `auto_ptr` converts from `auto_ptr< U >` (the GameCube compiler rejects its template friend).
#define RSTL_AUTO_PTR_CONVERSION (RSTL_VERSION >= RSTL_R3IJ)
// `auto_ptr::release` returns null when it does not own the item.
#define RSTL_AUTO_PTR_CHECKED_RELEASE (RSTL_VERSION >= RSTL_G2MEAB)
// `single_ptr` has a const-ref copy constructor that transfers ownership.
#define RSTL_SINGLE_PTR_TRANSFER (RSTL_VERSION >= RSTL_P2ME)
// ...through a `mutable` pointer (Prime and the prototype).
#define RSTL_SINGLE_PTR_MUTABLE ((RSTL_PRIME1 || RSTL_CORRUPTION) && RSTL_SINGLE_PTR_TRANSFER)
// `~single_ptr` deletes through `get()` instead of `mPtr`.
#define RSTL_SINGLE_PTR_DELETE_VIA_GET (RSTL_VERSION >= RSTL_R3IJ && !RSTL_ECHOES)
// The pointer constructor has a default argument (also used by array constructor thunks).
#define RSTL_SINGLE_PTR_DEFAULT_ARGUMENT (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_G2MEAB)
// `single_ptr::operator->` returns a plain `T*` and const `operator*` returns `const T&`.
#define RSTL_SINGLE_PTR_PLAIN_ACCESS (RSTL_CORRUPTION)
// `rc_ptr` is the standalone implementation counting through `rc_ptr_private::sNull`.
#define RSTL_RC_PTR_PRIVATE_COUNT (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION)
// `rc_ptr` keeps `const T* mPtr` and an `int* mCount`, and has converting copies and `Cast<U>()`.
#define RSTL_RC_PTR_INLINE_COUNT (RSTL_VERSION >= RSTL_R3IJ)
// rc_ptr equality is inline from the Echoes bonus disc onward.
#define RSTL_RC_PTR_INLINE_EQUALITY (RSTL_VERSION >= RSTL_P2ME)
// `~rc_ptr` carries the (empty) count precondition.
#define RSTL_RC_PTR_DTOR_PRECONDITION (!RSTL_CORRUPTION)
// `rc_ptr` accessors go through `GetPtr()` and `ReleaseData` deletes `mRefCount` directly.
#define RSTL_RC_PTR_GET_PTR_ACCESS (RSTL_PRIME1 || RSTL_CORRUPTION)
// `ncrc_ptr` has an explicit copy constructor with preconditions.
#define RSTL_NCRC_PTR_COPY_CTOR (RSTL_RC_PTR_PRIVATE_COUNT && !RSTL_CORRUPTION)
// `ownership_transfer::take_ownership` returns null when it does not own the object.
#define RSTL_OWNERSHIP_TRANSFER_CHECKED_TAKE                                                       \
  (RSTL_CORRUPTION || RSTL_VERSION >= RSTL_R3IJ)
// The copy owner allocates and clones in a separate member helper.
#define RSTL_COPY_OBJECT_CLONE_HELPER (RSTL_CORRUPTION)

// ============================================================================================
// rstl: iterators, math, functional and algorithm
// ============================================================================================

// `distance`, `advance` and their tag-dispatch helpers are `inline`.
#define RSTL_INLINE_ITERATOR_HELPERS (RSTL_VERSION >= RSTL_P2ME)
// `advance_iterator` is `inline`.
#define RSTL_INLINE_ADVANCE_ITERATOR                                                            \
  (RSTL_VERSION >= RSTL_P2ME && (!RSTL_CORRUPTION || RSTL_VERSION == RSTL_G2MEAB))
// Mutable pointer iterators increment their stored pointer with `+= 1`.
#define RSTL_POINTER_ITERATOR_COMPOUND_INCREMENT (RSTL_VERSION >= RSTL_GM8P_00)
// `pointer_iterator` `operator+` / `operator-` copy the iterator and use `+=` / `-=`.
#define RSTL_POINTER_ITERATOR_COPY_ARITHMETIC (RSTL_VERSION >= RSTL_R3ME_00)
// `min_val` / `max_val` exist and take their arguments by value.
#define RSTL_MIN_MAX_VAL (RSTL_VERSION >= RSTL_P2ME)
// `less` declares its own typedefs instead of deriving `binary_function`; `less< uint >` exists.
#define RSTL_LESS_WITHOUT_BASE (RSTL_VERSION >= RSTL_R3ME_00)
// `__insertion_sort` takes a non-const `first` and the partition loop is `for (;;)`.
#define RSTL_SORT_ECHOES_LOOPS (RSTL_VERSION >= RSTL_P2ME)
// `__insertion_sort` computes `t1 = next - 1` (Wii steps `t1 = next; --t1;`).
#define RSTL_INSERTION_SORT_NEXT_MINUS_ONE (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION)
// `lower_bound` advances `start` itself with a loop-local iterator.
#define RSTL_LOWER_BOUND_ADVANCES_START (RSTL_VERSION >= RSTL_P2ME)
// `lower_bound` declares `halfDist` before its loop.
#define RSTL_LOWER_BOUND_HOISTED_HALF_DIST (!RSTL_PRIME1)
// The comparator `lower_bound` follows the comparator `sort`, before `__sort3`.
#define RSTL_LOWER_BOUND_CMP_BEFORE_SORT3 (RSTL_CORRUPTION)
// `binary_find` and `equal_range` keep named `lower` / `found` locals.
#define RSTL_NAMED_SEARCH_LOCALS (RSTL_VERSION >= RSTL_R3IJ)
// `find_if` takes its predicate by value.
#define RSTL_FIND_IF_PRED_BY_VALUE (RSTL_CORRUPTION)
// Check that swap receives two distinct objects.
#define RSTL_SWAP_PRECONDITION (RSTL_VERSION != RSTL_G2MEAB)

// ============================================================================================
// rstl: vector
// ============================================================================================

// Members are declared in the class and defined outside it.
#define RSTL_VECTOR_OUT_OF_CLASS (RSTL_VERSION >= RSTL_P2ME)
// `assign` keeps its inline declaration.
#define RSTL_VECTOR_INLINE_DECLS (!RSTL_CORRUPTION)
// The vector copy constructor tests for empty storage through a mutable reference to its source.
#define RSTL_VECTOR_COPY_MUTABLE_SOURCE (RSTL_VERSION == RSTL_G2MEAB)
// `begin` builds the iterator from `mItems` instead of `data()`.
#define RSTL_VECTOR_ITEM_BEGIN (RSTL_VERSION >= RSTL_P2ME)
// `end` and `insert_into` bind their pointers to `T* const` locals.
#define RSTL_VECTOR_CONST_LOCALS (RSTL_VERSION >= RSTL_GM8P_00)
// `insert_into` destroys the moved-from element through a `T* const item` local.
#define RSTL_VECTOR_INSERT_CONST_ITEM (RSTL_VERSION < RSTL_P2ME)
// `insert_into` indexes the leading elements with a `long`.
#define RSTL_VECTOR_LONG_INSERT_INDEX (RSTL_VERSION >= RSTL_P2ME)
// `vector(int, const T&)` is one constructor with a defaulted allocator argument.
#define RSTL_VECTOR_DEFAULT_ALLOC_FILL_CTOR (RSTL_VERSION >= RSTL_P2ME)
// ...which carries the (empty) allocation precondition after allocating.
#define RSTL_VECTOR_FILL_CTOR_PRECONDITION (RSTL_CORRUPTION)
// The allocator-taking vector constructor uses size() and data() for the fill.
#define RSTL_VECTOR_FILL_ACCESSORS (RSTL_VERSION >= RSTL_GM8P_00 && RSTL_VERSION < RSTL_P2ME)
// `vector(int)` sets the count and leaves the elements uninitialized.
#define RSTL_VECTOR_UNINITIALIZED_COUNT_CTOR (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION)
// `vector(int)` only reserves, assigning `mCount` in the body.
#define RSTL_VECTOR_RESERVE_CTOR (RSTL_VERSION >= RSTL_R3ME_00)
// `vector(int)` keeps a positive-count check (retail Corruption profiles only).
#define RSTL_VECTOR_COUNT_CTOR_POSITIVE_CHECK (RSTL_CORRUPTION && RSTL_VERSION != RSTL_G2MEAB)
// The stream constructor reserves `count + mCount` elements.
#define RSTL_VECTOR_STREAM_RESERVE_APPEND (RSTL_VERSION >= RSTL_R32J)
// `assign` and CStringExtras fill with `push_back_unsafe`.
#define RSTL_VECTOR_PUSH_BACK_UNSAFE (RSTL_VERSION >= RSTL_P2ME)
// `push_back` appends without growing or checking capacity.
#define RSTL_VECTOR_UNCHECKED_PUSH_BACK (RSTL_VERSION >= RSTL_RM3E)
// `push_back` grows the storage, followed by `push_back_unsafe` and `pop_back`.
#define RSTL_VECTOR_GROWING_PUSH_BACK                                                              \
  (RSTL_VERSION >= RSTL_P2ME && !RSTL_VECTOR_UNCHECKED_PUSH_BACK)
// `push_back` asserts through `verify_capacity_failed`, with a `push_back_checked` wrapper.
#define RSTL_VECTOR_VERIFIED_PUSH_BACK (RSTL_VERSION == RSTL_G2MEAB)
// `resize_uninitialized` compares against `mCount` in a braced block.
#define RSTL_VECTOR_RESIZE_UNINITIALIZED_COUNT_CHECK (RSTL_CORRUPTION || RSTL_ECHOES_GC)
// The `erase` move loop declares its destination iterator before the source.
#define RSTL_VECTOR_ERASE_DEST_FIRST (RSTL_VERSION >= RSTL_R32J)

// ============================================================================================
// rstl: reserved_vector
// ============================================================================================

// `reserved_vector_traits` skips trivial destructor loops, and the count constructor is explicit.
#define RSTL_RESERVED_VECTOR_TRAITS (RSTL_VERSION >= RSTL_R3IJ)
// The count constructor exists.
#define RSTL_RESERVED_VECTOR_COUNT_CTOR (RSTL_RESERVED_VECTOR_TRAITS || RSTL_CORRUPTION)
// `reserved_vector_traits< int >` and `< u32 >` fill by value.
#define RSTL_RESERVED_VECTOR_INT_FILLS (RSTL_VERSION >= RSTL_R3ME_00)
// Echoes on Wii destroys the elements in `~reserved_vector` through `destroy_elements`.
#define RSTL_RESERVED_VECTOR_DTOR_HELPER (RSTL_VERSION >= RSTL_R32J && RSTL_ECHOES)
// Destroys through `destroy_elements` and defines `operator=` out of class.
#define RSTL_RESERVED_VECTOR_OUT_OF_CLASS (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION)
// The out-of-line `operator=` is `inline` unless `RSTL_DONT_INLINE_RESERVED_VECTOR` is defined.
#define RSTL_RESERVED_VECTOR_DONT_INLINE_OPTION (RSTL_CORRUPTION)
// Storage is an aligned `uchar` array (the prototype's is unaligned).
#define RSTL_RESERVED_VECTOR_ALIGNED_DATA (!RSTL_CORRUPTION)
// The copy constructor copies through raw pointers.
#define RSTL_RESERVED_VECTOR_RAW_COPY (RSTL_VERSION >= RSTL_P2ME)
// Copies use the fixed-storage element construction policy.
#define RSTL_RESERVED_VECTOR_POLICY_COPY (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_G2MEAB)
// `resize` also shrinks.
#define RSTL_RESERVED_VECTOR_SHRINKING_RESIZE (RSTL_VERSION >= RSTL_P2ME)
// `erase` destroys and reconstructs shifted elements instead of assigning them.
#define RSTL_RESERVED_VECTOR_ERASE_CONSTRUCT (RSTL_VERSION >= RSTL_R3ME_00)
// `destroy_elements` takes a plain `T*` and destroys `&ptr[i]`.
#define RSTL_RESERVED_VECTOR_DESTROY_INDEXED (RSTL_CORRUPTION)
// The const `operator[]` carries the index precondition.
#define RSTL_RESERVED_VECTOR_CONST_INDEX_PRECONDITION (RSTL_PRECONDITION_MACRO)
// `destroy_elements` and `reserved_vector(int, fill_type)` carry (empty) precondition statements.
#define RSTL_RESERVED_VECTOR_PROTO_PRECONDITIONS (RSTL_CORRUPTION)

// ============================================================================================
// rstl: list and listpool
// ============================================================================================

// Members are declared in the class and defined outside it.
#define RSTL_LIST_OUT_OF_CLASS (RSTL_VERSION >= RSTL_P2ME)
// The copy constructor guards the partial copy with a `destroy_helper`.
#define RSTL_LIST_COPY_DESTROY_GUARD (RSTL_VERSION < RSTL_P2ME)
// `destroy` calls `clear()` instead of erasing the range.
#define RSTL_LIST_DESTROY_CALLS_CLEAR (RSTL_VERSION >= RSTL_GM8P_00)
// Iterators have real postfix `++` / `--`.
#define RSTL_LIST_POSTFIX_ITERATORS (RSTL_VERSION >= RSTL_P2ME)
// The sentinel `mEmpty_prev` is a plain, unaligned pointer.
#define RSTL_LIST_PLAIN_SENTINEL (RSTL_VERSION >= RSTL_P2ME)
// `node` is a plain `uchar` item array, and `do_insert_before` reads `n->mPrev` directly.
#define RSTL_LIST_NODE_PLAIN (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_G2MEAB)
// Node construction sets the links through their setters.
#define RSTL_LIST_CREATE_NODE_SETTERS (RSTL_VERSION == RSTL_G2MEAB)
// GameCube Echoes directly assigns the links instead of constructing the node in place.
#define RSTL_LIST_CREATE_NODE_DIRECT RSTL_ECHOES_GC
// Insertion helpers take pointer elements by value.
#define RSTL_LIST_POINTER_VALUE_PARAM (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_G2MEAB)
// `exchange` links nodes through `mPrev` / `mNext`.
#define RSTL_LIST_EXCHANGE_DIRECT (RSTL_CORRUPTION)
// `sort` uses node cursors for both loops.
#define RSTL_LIST_SORT_NODE_CURSOR (RSTL_VERSION >= RSTL_G2MEAB)
// `listpool` holds an `Alloc mAllocator` member instead of deriving from `Alloc`.
#define RSTL_LISTPOOL_ALLOCATOR_MEMBER (RSTL_CORRUPTION)
// listpool destroys its items through a helper that takes a `T* const`.
#define RSTL_LISTPOOL_DESTROY_ITEM (RSTL_VERSION == RSTL_G2MEAB)
// `listpool` declares its insert cursors ahead of the item count.
#define RSTL_LISTPOOL_INSERT_DECLS_FIRST (RSTL_VERSION == RSTL_G2MEAB)
// `listpool`'s destructor, `insert` and `erase` are emitted out of line.
#define RSTL_LISTPOOL_OUT_OF_LINE (RSTL_VERSION == RSTL_G2MEAB)

// ============================================================================================
// rstl: bit_vector
// ============================================================================================

// `insert` counts up to `count`.
#define RSTL_BIT_VECTOR_COUNTED_INSERT (RSTL_VERSION >= RSTL_P2ME)
// `set_bit` takes its bit index as `const`.
#if RSTL_ECHOES_GC
#define RSTL_BIT_VECTOR_SET_BIT_CONST const
#else
#define RSTL_BIT_VECTOR_SET_BIT_CONST
#endif

// `const_linear_iterator` takes its owner as a `const` pointer.
#if RSTL_VERSION == RSTL_G2MEAB
#define RSTL_LINEAR_ITERATOR_OWNER_CONST const
#else
#define RSTL_LINEAR_ITERATOR_OWNER_CONST
#endif

// ============================================================================================
// rstl: red_black_tree, set and map
// ============================================================================================

// The tree's multi-key template parameter type (must agree with the games' stream constructors).
#if RSTL_PRIME1
#define RSTL_RBTREE_MULTI_TYPE bool
#else
#define RSTL_RBTREE_MULTI_TYPE int
#endif
// Lookups take keys through `tree_key_argument` (`int` and `uint` by value).
#define RSTL_RBTREE_KEY_ARGUMENT_TRAITS (RSTL_CORRUPTION)
#if RSTL_RBTREE_KEY_ARGUMENT_TRAITS
#define RSTL_RBTREE_KEY_ARGUMENT typename tree_key_argument< T >::type
#else
#define RSTL_RBTREE_KEY_ARGUMENT const T&
#endif
// Iterators take a third `bool` ctor argument, and `iterator::operator->` / `*` are non-const.
#define RSTL_RBTREE_PROTO_ITERATORS (RSTL_CORRUPTION)
#if RSTL_RBTREE_PROTO_ITERATORS
#define RSTL_RBTREE_ITERATOR_FLAG , false
#else
#define RSTL_RBTREE_ITERATOR_FLAG
#endif
// `iterator` has a non-const `get_node()` that hides the `const_iterator` one.
#define RSTL_RBTREE_ITERATOR_MUTABLE_GET_NODE (!RSTL_PRIME1)
// `node::mValue` carries `ALIGNAS`.
#define RSTL_RBTREE_NODE_ALIGNED (!RSTL_CORRUPTION)
// The tree has `destroy()` and a destroy-based destructor instead of going through `clear()`.
#define RSTL_RBTREE_DESTROY_HELPER (!RSTL_ECHOES_GC && !RSTL_STANDALONE_CORRUPTION)
// `find_node` returns through a ternary instead of a `noResult` flag.
#define RSTL_RBTREE_TERNARY_FIND (RSTL_VERSION >= RSTL_P2ME)
// ...directly, without a `result` local.
#define RSTL_RBTREE_DIRECT_FIND_RETURN (RSTL_CORRUPTION)
// `find_lower_bound` / `find_upper_bound` start with the (empty) root precondition.
#define RSTL_RBTREE_BOUND_PRECONDITION (RSTL_CORRUPTION)
// Out-of-line members in the prototype's order, using `get_left()` / `get_right()`.
#define RSTL_RBTREE_PROTO_OUT_OF_LINE (RSTL_CORRUPTION)
// `rbtree_rotate_left` / `rbtree_rotate_right` are `static` in rstl_map.cpp.
#define RSTL_RBTREE_STATIC_ROTATIONS RSTL_PRIME1
// Members are declared in the class and defined outside it.
#define RSTL_SET_OUT_OF_CLASS (RSTL_ECHOES_GC || RSTL_STANDALONE_CORRUPTION)
// The copy constructor is `inline`.
#define RSTL_SET_INLINE_COPY_CTOR (RSTL_VERSION < RSTL_GM8P_00 || RSTL_PRIME1)
// `set` wraps a `red_black_tree` member (`inner`) instead of deriving from it.
#define RSTL_SET_INNER_TREE (RSTL_CORRUPTION)

// ============================================================================================
// rstl: optional_object and optional_storage
// ============================================================================================

// Storage is an aligned `uchar` array and an aligned `bool` (otherwise a `uint` array).
#define RSTL_OPTIONAL_OBJECT_ALIGNED_STORAGE RSTL_ECHOES_GC
// Storage is a plain `uchar` array followed by `bool m_valid ATTRIBUTE_ALIGN(4)`.
#define RSTL_OPTIONAL_OBJECT_PLAIN_STORAGE (RSTL_VERSION == RSTL_G2MEAB)
// `optional_storage::m_data` carries `ALIGNAS(T)`.
#define RSTL_OPTIONAL_STORAGE_ALIGNED (!RSTL_CORRUPTION)
// The destructor destroys the value directly instead of calling `clear()`.
#define RSTL_OPTIONAL_DTOR_DESTROYS (RSTL_VERSION >= RSTL_GM8P_00)
// ...with a direct destructor call instead of `destroy`.
#define RSTL_OPTIONAL_DTOR_DIRECT_CALL (RSTL_VERSION >= RSTL_R32J)
// `operator=(optional_object_null)` exists and calls `clear()`.
#define RSTL_OPTIONAL_ASSIGN_NULL (RSTL_VERSION >= RSTL_R32J)
// The copy constructor reads validity through the accessor call.
#define RSTL_OPTIONAL_COPY_READS_VALID_CALL (RSTL_CORRUPTION)
// The copy constructor and `assign` carry (empty) precondition statements.
#define RSTL_OPTIONAL_PRECONDITIONS (RSTL_CORRUPTION)

// ============================================================================================
// rstl: string and rstl_strings.cpp
// ============================================================================================

// Members are declared in the class and defined outside it.
#define RSTL_STRING_OUT_OF_CLASS (RSTL_VERSION >= RSTL_P2ME)
// `mNull` is a `const` static initialized in the class instead of explicit specializations.
#define RSTL_STRING_INCLASS_NULL (RSTL_VERSION >= RSTL_RM3E)
// `mNull` is a non-const static.
#define RSTL_STRING_MUTABLE_NULL (RSTL_VERSION >= RSTL_P2ME && !RSTL_STRING_INCLASS_NULL)
// `compare(const _CharTp*, int)` and `operator==(const string&, const char*)` are inline.
#define RSTL_STRING_INLINE_CHAR_COMPARE 1
// The tail declares the literal factories and uses out-of-line string specializations.
#define RSTL_STRING_PREDECLARED_SPECIALIZATIONS (RSTL_VERSION >= RSTL_P2ME)
// All three mixed string comparisons are defined in string.hpp.
#define RSTL_STRING_INLINE_CSTR_COMPARISONS 1
// `operator+(const string&, const string&)` is inline.
#define RSTL_STRING_INLINE_CONCAT (RSTL_ECHOES || RSTL_STANDALONE_CORRUPTION)
// Characters are read with `ReadInt8()` instead of `Get< schar >()`.
#define RSTL_STRING_READ_INT8 (RSTL_VERSION >= RSTL_P2ME)
// The copy-on-write buffer is released with `CMemory::Free`.
#define RSTL_STRING_FREE_WITH_CMEMORY (RSTL_VERSION >= RSTL_P2ME)
// rstl_strings.cpp specializes `basic_string< char >::assign(const char*, int)`.
#define RSTL_STRING_ASSIGN_SPECIALIZATION (RSTL_VERSION >= RSTL_GM8P_00)
// `char_traits::assign(T*, int, T)` takes its value by value.
#define RSTL_STRING_TRAITS_VALUE_PARAM (RSTL_CORRUPTION)
// The single-character constructor accepts an allocator argument.
#define RSTL_STRING_CHAR_CTOR_ALLOCATOR (RSTL_CORRUPTION)
// Non-const indexing detaches the buffer; kept separate because it changes existing calls.
#define RSTL_STRING_WRITABLE_INDEX (RSTL_CORRUPTION)
// The `literal_t` constructor measures with a plain `end` pointer loop.
#define RSTL_STRING_SIMPLE_LITERAL_CTOR (RSTL_CORRUPTION)
// Echoes and later declare substr inline.
#if RSTL_PRIME1
#define RSTL_STRING_SUBSTR_INLINE
#else
#define RSTL_STRING_SUBSTR_INLINE inline
#endif
// The iterator-range constructor terminates with `Traits::eos()` instead of `0`.
#if RSTL_CORRUPTION
#define RSTL_STRING_RANGE_CTOR_EOS Traits::eos()
#else
#define RSTL_STRING_RANGE_CTOR_EOS 0
#endif
// The iterator-range constructor copies each byte as unsigned.
#define RSTL_STRING_RANGE_CTOR_UNSIGNED_COPY (RSTL_CORRUPTION)
// The default constructor carries the (empty) pointer precondition.
#define RSTL_STRING_DEFAULT_CTOR_PRECONDITION (RSTL_CORRUPTION)
// `~basic_string` carries the (empty) pointer precondition.
#define RSTL_STRING_DTOR_PRECONDITION (RSTL_PRECONDITION_MACRO && !RSTL_CORRUPTION)
// `internal_search` is declared `static inline` in the class.
#define RSTL_STRING_INLINE_SEARCH_DECL (RSTL_STRING_OUT_OF_CLASS && !RSTL_CORRUPTION)
// `internal_search` walks `match` and `search` iterators in step (supports `rfind`).
#define RSTL_STRING_MATCH_LOOP_SEARCH (RSTL_CORRUPTION)
// Reverse iterators copy from a const reference and decrement the stored iterator.
#define RSTL_STRING_REVERSE_ITERATOR_REF RSTL_CORRUPTION
// String factories, specializations and `operator+` overloads use Corruption's layout.
#define RSTL_STRING_PROTO_TAIL (RSTL_CORRUPTION)
// rstl_strings.cpp's definitions come in the prototype's order.
#define RSTL_STRINGS_PROTO_LAYOUT (RSTL_CORRUPTION)

// ============================================================================================
// rstl: StringExtras and CStringExtras.cpp
// ============================================================================================

// CStringExtras has `ConvertToReal` and `TrimString`, and `ConvertToANSI` appends each nonzero character.
#define RSTL_STRING_EXTRAS_ECHOES_API (RSTL_VERSION >= RSTL_P2ME)
// The unused string list factory is emitted (in PAL/JP Prime it would change the string pool).
#define RSTL_STRING_LIST_FACTORY (RSTL_VERSION >= RSTL_P2ME)
// `ConvertToUNICODE` returns early for an empty string.
#define RSTL_UNICODE_EMPTY_EARLY_RETURN (RSTL_VERSION >= RSTL_P2ME)
// The prototype's API: narrow-char lowercase, integer parsing and formatting.
#define RSTL_STRING_EXTRAS_PROTO_API (RSTL_CORRUPTION)
// `string::PutTo` stops after writing the null character instead of counting the length.
#define RSTL_STRING_PUT_UNTIL_NULL (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J)

// ============================================================================================
// Kyoto: across folders
// ============================================================================================

#ifndef RSTL_KYOTO_DEBUG_BUILD
// Debug build: asserts, debugger prints, source-line allocation tags and freed-block fills.
#define RSTL_KYOTO_DEBUG_BUILD (RSTL_VERSION == RSTL_G2MEAB)
#endif

// By-value scalar returns are `const` (CBasics::SwapBytes, SObjectTag::GetType, CRandom16).
#define RSTL_KYOTO_CONST_SCALAR_RETURNS RSTL_PRIME1
// `const` on by-value scalar parameters and returns that only Prime declares.
#if RSTL_KYOTO_CONST_SCALAR_RETURNS
#define RSTL_PRIME1_CONST const
#else
#define RSTL_PRIME1_CONST
#endif
// CPakFile's load lookups are `const`, so they search through const iterators.
#define RSTL_KYOTO_PAK_LOAD_CONST_LOOKUP (RSTL_PRIME1 && RSTL_VERSION >= RSTL_GM8E_02)
#if RSTL_KYOTO_PAK_LOAD_CONST_LOOKUP
#define RSTL_PAK_LOAD_CONST const
#else
#define RSTL_PAK_LOAD_CONST
#endif
// `const` member functions only Echoes declares, and `inline` only Prime declares.
#if RSTL_PRIME1
#define RSTL_ECHOES_CONST
#define RSTL_PRIME1_INLINE inline
#else
#define RSTL_ECHOES_CONST const
#define RSTL_PRIME1_INLINE
#endif
#if RSTL_CORRUPTION
#define RSTL_CORRUPTION_CONST const
#else
#define RSTL_CORRUPTION_CONST
#endif
// CColor() is yellow instead of magenta.
#define RSTL_KYOTO_YELLOW_DEFAULT_COLOR (RSTL_CORRUPTION)

// Two different vector tests: Corruption's `IsNormalizable` and the others' `CanBeNormalized`.
#if RSTL_CORRUPTION
#define RSTL_KYOTO_CAN_BE_NORMALIZED(v) (v).IsNormalizable()
#else
#define RSTL_KYOTO_CAN_BE_NORMALIZED(v) (v).CanBeNormalized()
#endif
// `const` by-value scalar parameters, returns and locals that Prime and Echoes declare and the
// prototype does not.
#if RSTL_CORRUPTION
#define RSTL_KYOTO_SCALAR_PARAM_CONST
#else
#define RSTL_KYOTO_SCALAR_PARAM_CONST const
#endif
// The prototype's PVS octree traversal and its leaf bounds helper, and its `GetVisSet` local order.
#define RSTL_KYOTO_PVS_PROTO_TRAVERSAL (RSTL_VERSION == RSTL_G2MEAB)
// The CCast conversion that reads a PVS octree node byte.
#if RSTL_KYOTO_PVS_PROTO_TRAVERSAL
#define RSTL_KYOTO_PVS_NODE_CAST ToChar
#else
#define RSTL_KYOTO_PVS_NODE_CAST ToUint8
#endif
// The prototype's CMath solver and noise forms.
#define RSTL_KYOTO_MATH_PROTO_SOLVERS (RSTL_VERSION == RSTL_G2MEAB)
// The prototype's CMayaSpline intersection filter reads the next value through a reference.
#define RSTL_KYOTO_MAYA_SPLINE_INTERSECTION_REFERENCE (RSTL_VERSION == RSTL_G2MEAB)
// The prototype's CTransform4f::TransformPointArray loads each point one iteration ahead.
#define RSTL_KYOTO_TRANSFORM_POINT_LOOKAHEAD (RSTL_VERSION == RSTL_G2MEAB)
// The prototype's CFBFullBodyAspectsForStream reads its sample time through a non-const cast.
#define RSTL_KYOTO_FB_STREAM_MUTABLE_SAMPLE (RSTL_VERSION == RSTL_G2MEAB)
// The GameCube Echoes and Corruption prototype cubic solvers validate the computed roots.
#define RSTL_KYOTO_MATH_CUBIC_VALIDATION (RSTL_ECHOES_GC || RSTL_KYOTO_MATH_PROTO_SOLVERS)
// The tween base owns the blend-root flags in Prime and all GameCube Echoes builds.
#define RSTL_KYOTO_BLEND_ROOT_FLAGS_IN_TWEEN_BASE (RSTL_PRIME1 || RSTL_ECHOES_GC)
// The prototype's TTokenSet exact-compare case order, lower-cased locals and by-value const char.
#define RSTL_KYOTO_TOKEN_SET_PROTO_FORMS (RSTL_VERSION == RSTL_G2MEAB)
// Small value types declare their rstl container copy policies.
#define RSTL_KYOTO_CONSTRUCTION_POLICIES (!RSTL_PRIME1)
// CAssetId is the prototype's class (Kyoto/CAssetId.hpp) instead of a `uint`.
#define RSTL_KYOTO_ASSET_ID_CLASS (RSTL_CORRUPTION)
// Resource factories receive the loaded buffer and size instead of a CInputStream.
#define RSTL_KYOTO_BUFFER_FACTORIES (RSTL_CORRUPTION)
// Spellings only the prototype's units use where Echoes' equivalent compiles differently.
#define RSTL_KYOTO_PROTO_SOURCE_FORMS (RSTL_CORRUPTION)
// CGameAllocator block headers take the previous block by reference and get their post guard from a
// helper.
#define RSTL_KYOTO_GAME_MEM_INFO_GUARD_HELPER (!RSTL_CORRUPTION || RSTL_VERSION == RSTL_G2MEAB)

// Expands to `virtual` on the Wii (Trilogy) versions only, for members that became virtual there.
#if RSTL_VERSION >= RSTL_R32J
#define RSTL_TRILOGY_VIRTUAL virtual
#else
#define RSTL_TRILOGY_VIRTUAL
#endif

// ============================================================================================
// Kyoto: top-level files (resources, paks, tokens, object tags, DVD requests)
// ============================================================================================

// SObjectTag's default constructor sets an invalid type and asset ID.
#define RSTL_KYOTO_OBJECT_TAG_DEFAULT_INVALID (RSTL_CORRUPTION)
// SObjectTag is declared trivially constructible for rstl containers.
#define RSTL_KYOTO_OBJECT_TAG_TRIVIAL (!RSTL_PRIME1)
// SObjectTag has a user-declared copy constructor.
#define RSTL_KYOTO_OBJECT_TAG_COPY_CTOR (RSTL_PRIME1 || RSTL_CORRUPTION)
// TUniqueId's data is a `uint`.
#define RSTL_KYOTO_UINT_UNIQUE_ID (RSTL_CORRUPTION)
// IObjectStore declares a pure virtual destructor ahead of its other virtuals.
#define RSTL_KYOTO_OBJECT_STORE_VIRTUAL_DTOR (RSTL_CORRUPTION)
// CObjectReference::AddReference is defined out of line.
#define RSTL_KYOTO_OBJECT_REFERENCE_ADD_OUT_OF_LINE (RSTL_CORRUPTION)
// The demo discs' CObjectReference packs its counts into one word, as Prime's does.
#define RSTL_KYOTO_OBJECT_REFERENCE_PACKED_COUNTS (RSTL_PRIME1 || RSTL_ECHOES_DEMO)
// The demo discs' CModelFlags::DepthBackwards only sets the greater-depth flag, as Prime's does.
#define RSTL_KYOTO_MODEL_FLAGS_DEPTH_BACKWARDS_SET_ONLY (RSTL_ECHOES_DEMO)
// Corruption's CModelFlags: renumbered blend modes, depth bits that disable instead of enable,
// and the disabled/enabled visibility masks.
#define RSTL_KYOTO_MODEL_FLAGS_VISIBILITY (RSTL_CORRUPTION)
// CModel keeps a texture list per material set (SShader); Corruption's keeps none.
#define RSTL_KYOTO_MODEL_SHADER_SETS (!RSTL_CORRUPTION)
// CModel stores how many positions and normals its data holds.
#define RSTL_KYOTO_MODEL_VERTEX_COUNTS (RSTL_CORRUPTION && RSTL_VERSION != RSTL_G2MEAB)
// CSkinnedModel draws its surfaces as lines while CCubeModel's wireframe mode is on.
#define RSTL_KYOTO_SKINNED_MODEL_WIREFRAME (RSTL_VERSION == RSTL_G2MEAB)
// CCubeModel reads its materials into CMaterialDataFactory records and CCubeMaterial draws them in
// passes, with the textures tracked by CMaterialTextureState.
#define RSTL_KYOTO_MATERIAL_RECORDS (RSTL_CORRUPTION)
// IObj and CObjOwnerDerivedFromIObjUntyped declare their destructors inline in the class.
#define RSTL_KYOTO_IOBJ_INLINE_DTOR (RSTL_CORRUPTION)
// TObjOwnerParam::GetData returns the held value by const reference.
#define RSTL_KYOTO_PARAM_DATA_REFERENCE (RSTL_PRIME1 || RSTL_CORRUPTION)
// CSimplePool's resource map orders tags by id, then by type.
#define RSTL_KYOTO_POOL_TAG_TYPE_TIEBREAK (RSTL_CORRUPTION)
// `const` on the pointers that CBlockInstruction::Invoke, CRumbleVoice::GetIntensity,
// CMotionSpline::GetPositionByLength and CGuiTextSupport::CheckAndRebuildTextBuffer read members
// through.
#if RSTL_CORRUPTION
#define RSTL_KYOTO_LOCAL_POINTER_CONST
#else
#define RSTL_KYOTO_LOCAL_POINTER_CONST const
#endif
// CResLoader looks for network assets before the paks.
#define RSTL_KYOTO_RES_LOADER_NETWORK_ASSETS (RSTL_CORRUPTION)
// CResFactory::GetResourceIdToNameList is defined in its header.
#define RSTL_KYOTO_RES_FACTORY_INLINE_NAME_LIST (RSTL_CORRUPTION)
// Corruption's CPakFile: asset names, a 16 KB header read, CAssetTypesList type indices,
// out-of-line CResInfo copies and invalid-ID default records.
#define RSTL_KYOTO_PAK_FILE_CORRUPTION (RSTL_CORRUPTION)
// CDependencyGroupToken is defined in CDependencyGroup.cpp.
#define RSTL_KYOTO_DEPENDENCY_GROUP_TOKEN (!RSTL_PRIME1)
// CDependencyGroup::ReadFromStream appends its tags with `push_back_unsafe`.
#define RSTL_KYOTO_DEPENDENCY_PUSH_UNSAFE (!RSTL_PRIME1)
// CRandom16::Float draws 28 bits from the seed directly and GetRandomNumber asserts a generator.
#define RSTL_KYOTO_RANDOM16_PROTOTYPE (RSTL_CORRUPTION)
// Wii ARAM tokens wait for the DMA instead of polling their status.
#define RSTL_KYOTO_ARAM_TOKEN_SYNC_WAIT (RSTL_VERSION >= RSTL_RM3E)
// CDvdRequest has the `IsReady` virtual (Wii).
#define RSTL_KYOTO_DVD_REQUEST_READY (RSTL_VERSION >= RSTL_RM3E)
// The DVD media type is 2 (Wii Prime and Echoes) instead of 1.
#if RSTL_VERSION >= RSTL_R3IJ && (RSTL_PRIME1 || defined(PRIME2))
#define RSTL_KYOTO_DVD_REQUEST_MEDIA_TYPE_2 1
#else
#define RSTL_KYOTO_DVD_REQUEST_MEDIA_TYPE_2 0
#endif

// ============================================================================================
// Kyoto/Alloc
// ============================================================================================

// Wii allocators manage separate MEM1 and MEM2 heaps.
#define RSTL_KYOTO_ALLOCATOR_MULTIPLE_HEAPS (RSTL_VERSION >= RSTL_RM3E)
// The medium pool's size-range search and puddle flag (Trilogy built without PRIME1 or PRIME2).
#if RSTL_VERSION >= RSTL_R3ME_00 && !RSTL_PRIME1 && !defined(PRIME2)
#define RSTL_KYOTO_ALLOCATOR_EXTENDED_MEDIUM_POOL 1
#else
#define RSTL_KYOTO_ALLOCATOR_EXTENDED_MEDIUM_POOL 0
#endif
// IAllocator has `OffsetFakeStatics` (single-heap builds, and Prime and Echoes on Wii).
#if !RSTL_KYOTO_ALLOCATOR_MULTIPLE_HEAPS || RSTL_PRIME1 || defined(PRIME2)
#define RSTL_KYOTO_ALLOCATOR_OFFSET_FAKE_STATICS 1
#else
#define RSTL_KYOTO_ALLOCATOR_OFFSET_FAKE_STATICS 0
#endif
// `GetMetrics(bool resetPeriodicPeak, bool resetPeak)` and the periodic peak in `SMetrics`.
#define RSTL_KYOTO_ALLOCATOR_METRICS_RESET (!RSTL_PRIME1)
#define RSTL_KYOTO_ALLOCATOR_SMALL_POOL_ENTRIES (RSTL_KYOTO_DEBUG_BUILD ? 0x36000 : 0x2c000)
// `SMetrics` declares a copy constructor.
#define RSTL_KYOTO_METRICS_COPY_CTOR (!RSTL_PRIME1 && !RSTL_CORRUPTION)
// CGameAllocator::Alloc queries pool statistics and call-stack text whose results are unused.
#define RSTL_KYOTO_ALLOCATOR_DEBUG_QUERIES (RSTL_PRIME1 || RSTL_CORRUPTION)
// CGameAllocator::DumpAllocations calls the unit's `GetLargestFreeChunk`.
#define RSTL_KYOTO_ALLOCATOR_LARGEST_FREE_CHUNK (RSTL_PRIME1 || RSTL_KYOTO_DEBUG_BUILD)
// Wii's small pool records the last allocation size and returns a block count from Free.
#define RSTL_KYOTO_SMALL_ALLOC_POOL_BLOCK_COUNTS (RSTL_VERSION >= RSTL_RM3E)
// CCallStack also declares the prototype's (int, const char*, const char*) constructor.
#define RSTL_KYOTO_CALLSTACK_SIGNED_CTOR (RSTL_VERSION == RSTL_G2MEAB)
// Corruption's Wii modules import Free(void*); Echoes' Wii modules import Free(const void*).
#if (RSTL_VERSION >= RSTL_RM3E && RSTL_VERSION <= RSTL_RM3J) ||                                       \
    (defined(PRIME3) && RSTL_VERSION >= RSTL_R3ME_00)
#define RSTL_KYOTO_CMEMORY_MUTABLE_FREE 1
#else
#define RSTL_KYOTO_CMEMORY_MUTABLE_FREE 0
#endif

// ============================================================================================
// Kyoto/Animation
// ============================================================================================

// CLinearAnimationTimeScale::CFunctionDescription members are const.
#if RSTL_CORRUPTION
#define RSTL_KYOTO_TIMESCALE_CONST const
#else
#define RSTL_KYOTO_TIMESCALE_CONST
#endif
// PAL and Japanese GameCube Prime use the shared inline time-scale constructor.
#define RSTL_KYOTO_INLINE_TIMESCALE_CTOR                                                           \
  (!RSTL_PRIME1 || (RSTL_VERSION >= RSTL_GM8P_00 && RSTL_VERSION < RSTL_P2ME))
// PAL and Japanese GameCube Prime emit the segment map constructor after Insert and Clear.
#if RSTL_VERSION >= RSTL_GM8P_00 && RSTL_VERSION < RSTL_P2ME
#define RSTL_KYOTO_SEGID_MAP_CTOR_INLINE
#else
#define RSTL_KYOTO_SEGID_MAP_CTOR_INLINE inline
#endif
// CSegIdList's destructor is defined in CSegIdList.cpp.
#define RSTL_KYOTO_SEGIDLIST_OUT_OF_LINE_DTOR (RSTL_CORRUPTION)
// Statement count per set and number of locked-cache slots.
#if RSTL_CORRUPTION
#define RSTL_KYOTO_SEGMENT_COUNT 150
#define RSTL_KYOTO_SEGMENT_SLOT_COUNT 2
#else
#define RSTL_KYOTO_SEGMENT_COUNT 100
#define RSTL_KYOTO_SEGMENT_SLOT_COUNT (RSTL_PRIME1 ? 5 : 3)
#endif
// CStackSegStatementSet is a word larger than its base.
#define RSTL_KYOTO_STACK_SEG_SET_EXTRA_WORD (RSTL_ECHOES || RSTL_VERSION == RSTL_G2MEAB)
// CCardFileInfo has synchronous reads and writes and reports its progress to the debugger;
// SMemoryCardFileInfo is absent.
#define RSTL_KYOTO_CARD_SYNC_IO (RSTL_VERSION == RSTL_G2MEAB)
// CCardFileInfo::GetStatus keeps the icon format in an int instead of its enum.
#define RSTL_KYOTO_CARD_ICON_FORMAT_INT (RSTL_VERSION == RSTL_G2MEAB)
// Reconstructions of functions that are stripped from the G2MEAB link.
#define RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS (RSTL_VERSION == RSTL_G2MEAB)
// CCharLayoutInfo builds its linear data from the node map; the Wii builds use the accessor.
#define RSTL_KYOTO_LAYOUT_NODE_MAP_LOOKUP (RSTL_VERSION < RSTL_R3IJ)
// Animation sets key animations by asset ID; points of interest can name assets and carry a segment
// mask, and animations have visibility tracks.
#define RSTL_KYOTO_ANIMATION_ASSET_SETS (RSTL_CORRUPTION)
// CPoseAsTransforms_Linear::BuildPose names the element and rotation storage before making its
// iterators. The G2MEAB code needs it; the G2ME01 and G2MP01 code needs plain begin() calls.
#define RSTL_KYOTO_POSE_NAMED_STORAGE (RSTL_CORRUPTION)
// The frame-copy loops of CAnimSource also branch on the zero-offset flag for missing rotations.
#define RSTL_ANIM_SOURCE_ZERO_ROTATION_BRANCH (RSTL_VERSION == RSTL_G2MEAB)
// CAnimSource's copied frame index has the type of the frame lookup parameters.
#define RSTL_ANIM_SOURCE_UINT_COPY_FRAME (RSTL_VERSION == RSTL_G2MEAB)
// CTreeUtils can replace a phase transition by a plain one of the same duration.
#define RSTL_KYOTO_TRANSITION_PHASE_CONVERSION (RSTL_VERSION == RSTL_G2MEAB)
// CAdvancementDeltas defines the translation-only and rotation-only blends.
#define RSTL_KYOTO_ADVANCEMENT_PARTIAL_BLENDS (RSTL_CORRUPTION)
//
#if RSTL_VERSION < RSTL_GM8P_00
#define RSTL_KYOTO_ANIMATION_INLINE inline
#else
#define RSTL_KYOTO_ANIMATION_INLINE
#endif

// ============================================================================================
// Kyoto/Audio
// ============================================================================================

// The sound channel array and cleanup loop grow in the Wii ports of Prime and Echoes.
#define RSTL_SFX_EXTRA_CHANNELS (RSTL_VERSION >= RSTL_R3IJ && (RSTL_PRIME1 || RSTL_ECHOES))
// The MusyX audio system gates the console DMA callback while it is being replaced.
#define RSTL_AI_CALLBACK_USES_AUDIO_SYS (!RSTL_CORRUPTION)
// Wii Echoes zeroes the audio effect with CBasics and defines the name methods out of line.
#define RSTL_AUDIO_EFFECT_WII (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J)
// GameCube RSF audio and the G.721 decoder share one translation unit.
#define RSTL_RSF_AUDIO_INCLUDES_G721                                                               \
  ((RSTL_VERSION >= RSTL_GM8E_00 && RSTL_VERSION <= RSTL_G2MJ) || RSTL_VERSION == RSTL_G2MEAB)
// CRSFAudio names its controls StartMixOut and StopMixOut and asks CAudioManager for the speaker
// mode.
#define RSTL_RSF_AUDIO_MIX_OUT (RSTL_VERSION == RSTL_G2MEAB)
// DSP streams and DVD audio are stubbed out.
#define RSTL_STUBBED_AUDIO_STREAMS (RSTL_VERSION == RSTL_G2MEAB)
// Wii Echoes passes the input mix through while RSF decoding is muted.
#define RSTL_RSF_AUDIO_MUTE_PASSTHROUGH (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J)

// ============================================================================================
// Kyoto/Basics
// ============================================================================================

// Wii Prime runs on the Revolution SDK: CBasics::Init calls NANDInit, CStopwatch::Wait uses fabsf.
#define RSTL_KYOTO_REVOLUTION_SDK (RSTL_PRIME1 && RSTL_VERSION >= RSTL_R3IJ)
// CBasics::ZeroMemory/CopyMemory are defined in CBasicsDolphin.cpp (Prime Trilogy's are not).
#define RSTL_KYOTO_BLOCK_MEMORY_FUNCTIONS (!RSTL_PRIME1)
// Wii uses a cache-block fill for nonzero bytes as well.
#define RSTL_KYOTO_BLOCK_MEMORY_FILL (RSTL_VERSION >= RSTL_R3IJ)
// CCast overloads only Prime declares: ToUint32(uint), ToReal32(const short&), ToInt32(double).
#define RSTL_KYOTO_CAST_PRIME_OVERLOADS RSTL_PRIME1
// CCast::ToReal32(int) exists (not in the prototype).
#define RSTL_KYOTO_CAST_REAL32_INT (!RSTL_CORRUPTION)
// CCast::ToUint32(int) exists (prototype only).
#define RSTL_KYOTO_CAST_UINT32_INT (RSTL_CORRUPTION)
// CStopwatch::Wait skips waits at or below FLT_EPSILON.
#define RSTL_KYOTO_STOPWATCH_EPSILON_WAIT (!RSTL_PRIME1)
// Stringize uses `vsnprintf` instead of `vsprintf`.
#define RSTL_KYOTO_STRINGIZE_VSNPRINTF (!RSTL_PRIME1 || RSTL_VERSION >= RSTL_R3IJ)
// Stringize has a `va_list` overload.
#define RSTL_KYOTO_STRINGIZE_VA_LIST (RSTL_VERSION >= RSTL_G2MEAB)
// The variadic Stringize delegates to the `va_list` overload.
#define RSTL_KYOTO_STRINGIZE_DELEGATES (RSTL_CORRUPTION)
// Address queries follow the prototype's existing int interface.
#define RSTL_KYOTO_REL_DEBUG_INT_ADDRESS (RSTL_VERSION == RSTL_G2MEAB)
// TAverage holds its values in a member vector instead of deriving from it.
#define RSTL_KYOTO_AVERAGE_MEMBER (!RSTL_PRIME1)
// TTokenSet::ToLower takes its character by const value (this changes the emitted code).
#if RSTL_KYOTO_TOKEN_SET_PROTO_FORMS
#define RSTL_KYOTO_TOKEN_SET_CHAR_PARAM const char
#else
#define RSTL_KYOTO_TOKEN_SET_CHAR_PARAM char
#endif
// The fatal error handler switches to a clean OSContext and waits for controller port 1.
#define RSTL_KYOTO_ERROR_HANDLER_NEW_CONTEXT (RSTL_VERSION >= RSTL_GM8E_01)
// Echoes' fatal error handler: halts audio and DVD, resets when idle, names REL addresses.
#define RSTL_KYOTO_REL_ERROR_HANDLER (!RSTL_PRIME1)
// The GameCube error renderer remains compiled independently of the debug assertion macros.
#define RSTL_KYOTO_FATAL_GRAPHICS (RSTL_VERSION < RSTL_RM3E)
// The fatal print entry reports through a stored OSContext when one is set, and only saves the
// current context otherwise (Wii Echoes and MP3).
#define RSTL_KYOTO_FATAL_STORED_CONTEXT (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J)
// BUILD_TIME_DUMMY holds a real build string instead of padding.
#define RSTL_KYOTO_BUILD_TIME_STRING (!RSTL_PRIME1)
// Echoes PAL's build string.
#define RSTL_KYOTO_BUILD_TIME_PAL (RSTL_VERSION == RSTL_G2MP)
// Echoes NTSC-J's build string.
#define RSTL_KYOTO_BUILD_TIME_JAPAN (RSTL_VERSION == RSTL_G2MJ)
// COsContext's Wii MEM1/MEM2 arenas and preallocated video buffers.
#define RSTL_KYOTO_WII_OS_CONTEXT (RSTL_VERSION >= RSTL_RM3E)
// COsContext stores OSGetLanguage() and reserves a graphics arena block.
#define RSTL_KYOTO_OS_CONTEXT_ARENA_BLOCK                                                          \
  (!RSTL_PRIME1 || RSTL_VERSION == RSTL_GM8P_00 || RSTL_KYOTO_WII_OS_CONTEXT)
// Echoes NTSC-J forces Japanese, shrinks the graphics arena block and FIFO, and centres inline
// images.
#define RSTL_KYOTO_ECHOES_JAPAN (RSTL_VERSION == RSTL_G2MJ)
// Echoes NTSC-J and Wii keep silent auxiliary callbacks installed.
#define RSTL_KYOTO_SILENT_AUX_CALLBACKS                                                            \
  (!RSTL_PRIME1 && !RSTL_CORRUPTION && RSTL_VERSION >= RSTL_G2MJ)
// COsContext has a virtual destructor.
#define RSTL_KYOTO_OS_CONTEXT_VIRTUAL (RSTL_CORRUPTION || RSTL_KYOTO_WII_OS_CONTEXT)
// Non-Prime Wii builds keep the system aspect ratio in a separate word after the language.
#define RSTL_KYOTO_OS_CONTEXT_ASPECT_RATIO (!RSTL_PRIME1 && RSTL_KYOTO_WII_OS_CONTEXT)
// COsContext has an extra word before the MEM1 arena (Trilogy built without PRIME1 or PRIME2).
#if RSTL_VERSION >= RSTL_R3ME_00 && !RSTL_PRIME1 && !defined(PRIME2)
#define RSTL_KYOTO_OS_CONTEXT_EXTRA_ARENA_FIELD 1
#else
#define RSTL_KYOTO_OS_CONTEXT_EXTRA_ARENA_FIELD 0
#endif
// Prime Trilogy reserves a larger auxiliary GPU buffer.
#define RSTL_KYOTO_OS_CONTEXT_LARGE_GPU_BUFFER (RSTL_PRIME1 && RSTL_VERSION >= RSTL_R3ME_00)

// ============================================================================================
// Kyoto/Graphics
// ============================================================================================

// Corruption's CGraphics: lighting modes, draw-sync tokens, alpha contexts, a uchar light mask
// and a blue clear color.
#define RSTL_KYOTO_GRAPHICS_CORRUPTION (RSTL_CORRUPTION)
// Retraces with an unchanged FIFO overflow count before aborting a stalled frame.
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
#define RSTL_KYOTO_GRAPHICS_STALLED_RETRACE_LIMIT 60
#else
#define RSTL_KYOTO_GRAPHICS_STALLED_RETRACE_LIMIT 10
#endif
// CGraphics allocates its video buffers from the OS arena block (PAL Prime and all non-Prime).
#define RSTL_KYOTO_GRAPHICS_ARENA (!RSTL_PRIME1 || RSTL_VERSION == RSTL_GM8P_00)
// PAL builds switch between 50 Hz PAL and EURGB60 instead of progressive scan.
#define RSTL_KYOTO_PAL_VIDEO (RSTL_VERSION == RSTL_GM8P_00 || RSTL_VERSION == RSTL_G2MP)
// CGraphics::ConfigureVideoMode takes its progressive flag as a `uchar`.
#define RSTL_KYOTO_UCHAR_VIDEO_MODE_FLAG (RSTL_VERSION >= RSTL_GM8P_00 && !RSTL_CORRUPTION)
// CGraphics::InitGraphicsFifo sets the fifo base again before its limits.
#define RSTL_KYOTO_GRAPHICS_FIFO_REBASE                                                            \
  (RSTL_VERSION == RSTL_G2MP || RSTL_VERSION == RSTL_G2MJ || RSTL_CORRUPTION)
// CGraphics can render streamed primitives with a per-vertex delay.
#define RSTL_KYOTO_GRAPHICS_STREAM_VERTEX_DELAY (!RSTL_PRIME1 && !RSTL_CORRUPTION)
// GXGetGPFifo copies the FIFO into an output object instead of returning a pointer.
#define RSTL_KYOTO_FIFO_COPY                                                                       \
  ((RSTL_VERSION >= RSTL_RM3E && RSTL_VERSION <= RSTL_RM3J) || RSTL_VERSION >= RSTL_R3IJ)
// Display-list triangle loops keep the packet's 16-bit vertex count.
#define RSTL_KYOTO_DISPLAY_LIST_SHORT_COUNT (RSTL_VERSION >= RSTL_RM3E)
// The prototype keeps the material projection transform and INCA color beside the portal plane.
#define RSTL_KYOTO_PORTAL_PLANE_MATERIAL_GLOBALS (RSTL_VERSION == RSTL_G2MEAB)
// The prototype keeps the vertex stride in a local in the triangle and fan loops.
#define RSTL_KYOTO_DISPLAY_LIST_STRIDE_LOCALS (RSTL_VERSION == RSTL_G2MEAB)
// Corruption's CGX: extended GX state, out-of-line helpers, apply_fog in the header and its own
// function order.
#define RSTL_KYOTO_CGX_CORRUPTION (RSTL_CORRUPTION)
// CGX_Impl.hpp gives its includers inline TEV, channel, alpha-compare and texture-coordinate
// setters. From PAL Prime on they are defined only in CGX.cpp, so callers no longer inline them.
#define RSTL_KYOTO_CGX_INLINE_SETTERS (RSTL_PRIME1 && RSTL_VERSION < RSTL_GM8P_00)
// CGX::ResetGXStates sets the XF flush delay and the dither mode (of Prime, only GM8J01_00).
#define RSTL_KYOTO_CGX_RESET_MISC (!RSTL_PRIME1 || RSTL_VERSION == RSTL_GM8J_00)
// CGX keeps its state behind the `.sdata` pointer `CGX::gpGXState`.
#define RSTL_CGX_STATE_POINTER RSTL_ECHOES_GC
// Corruption's CLight: processed color, no hard-light helpers, and its own function order.
#define RSTL_KYOTO_LIGHT_CORRUPTION (RSTL_CORRUPTION)
// Wii builds read the CColor constants directly instead of through getters.
#define RSTL_CCOLOR_INLINE_CONSTANTS (RSTL_VERSION >= RSTL_RM3E)
// CColor::ToRGB5A3 widens its channels to `uint`.
#define RSTL_KYOTO_COLOR_UINT_RGB5A3_CHANNELS (RSTL_CORRUPTION)
// CDrawStringOptions stores extra character spacing from PAL onward.
#define RSTL_KYOTO_CHARACTER_SPACING (RSTL_VERSION >= RSTL_GM8P_00)
// From PAL on, CSaveableState passes an allocator when constructing its text color vector.
#define RSTL_KYOTO_TEXT_COLOR_ALLOCATOR (RSTL_VERSION >= RSTL_GM8P_00)
// CGraphicsPalette can keep its entries in GPU memory (otherwise UnLock stores the entry range).
#define RSTL_KYOTO_PALETTE_GPU_MEMORY (RSTL_CORRUPTION)
// GPUMemory::EnsureAllocation marks itself allocating once it has the memory.
#define RSTL_KYOTO_GPU_MEMORY_LATE_ALLOCATION_FLAG (RSTL_CORRUPTION)
// GPUMemory tracks central 64-bit draw-sync tokens and peak buffer usage.
#define RSTL_KYOTO_GPU_MEMORY_EXTENDED_TOKENS (RSTL_VERSION == RSTL_G2MEAB)
// CTexture can cap a texture's size as it loads and records the mip bytes it skips.
#define RSTL_KYOTO_TEXTURE_SECONDARY_MEMORY (RSTL_CORRUPTION)
// The ordinary spare-texture loader takes a min/mag filter.
#define RSTL_KYOTO_SPARE_TEXTURE_FILTER                                                          \
  (RSTL_CORRUPTION || (!RSTL_PRIME1 && RSTL_VERSION == RSTL_R3MP_00))
// The CI spare-texture loader takes a filter.
#define RSTL_KYOTO_SPARE_CI_TEXTURE_FILTER (RSTL_CORRUPTION)
// CMoviePlayer::InitializeTextures appends its texture sets with `push_back_unsafe`.
#define RSTL_KYOTO_MOVIE_TEXTURE_PUSH_UNSAFE (!RSTL_PRIME1 && !RSTL_CORRUPTION)
#define RSTL_KYOTO_MOVIE_READ_BEFORE_DECODE (RSTL_VERSION >= RSTL_GM8E_01)
// CMoviePlayer::DecodeFromRead warns separately about oversized 60fps and other frames.
#define RSTL_KYOTO_MOVIE_FRAME_SIZE_WARNINGS (RSTL_CORRUPTION)
// The THP movie unit owns CAudioSys's volume scale table.
#define RSTL_KYOTO_MOVIE_OWNS_VOLUME_TABLE (RSTL_CORRUPTION)
// THP rendering restores alpha updates after drawing a frame.
#define RSTL_KYOTO_MOVIE_RESTORE_ALPHA_UPDATE (RSTL_CORRUPTION)

// ============================================================================================
// Kyoto/Input
// ============================================================================================

// The Revolution controller interface.
#define RSTL_CONTROLLER_WII (RSTL_VERSION >= RSTL_RM3E)
// Later controllers add acceptance and motion-activity slots.
// The prototype reads its Revolution controllers through the wpadEmu KPAD library.
#define RSTL_KYOTO_WPAD_EMU_CONTROLLER (RSTL_VERSION == RSTL_G2MEAB)
// `const` by-value parameters that every build declares except the prototype's wpadEmu rumble.
#if RSTL_KYOTO_WPAD_EMU_CONTROLLER
#define RSTL_KYOTO_CONST_UNLESS_WPAD_EMU
#else
#define RSTL_KYOTO_CONST_UNLESS_WPAD_EMU const
#endif
#define RSTL_CONTROLLER_EXTENDED_VIRTUALS (RSTL_VERSION >= RSTL_RM3P)
// CRevolutionController supports up to four channels (`SetMaxControllers`); Wii Echoes only.
#if defined(PRIME2) && RSTL_VERSION >= RSTL_R32J
#define RSTL_CONTROLLER_CHANNEL_LIMIT 1
#else
#define RSTL_CONTROLLER_CHANNEL_LIMIT 0
#endif
// CFinalInput, in version order.
// GameCube Echoes (10-15) packs the four analog press flags into the first button bitfield (0x2c
// bytes); GameCube Prime (0-7) keeps them as separate bools ahead of the bitfields (0x30).
#define RSTL_FINAL_INPUT_PACKED_FLAGS RSTL_ECHOES_GC
// The Corruption prototype (20) snapshots the whole pad (CControllerGamepadData, 0x108 bytes).
#define RSTL_FINAL_INPUT_PAD_SNAPSHOT (RSTL_VERSION == RSTL_G2MEAB)
// Corruption retail (21-23, provisional) and the Wii builds (30-41) hold a CControllerData.
#define RSTL_FINAL_INPUT_CONTROLLER_DATA (RSTL_VERSION >= RSTL_RM3E)
// The analog thresholds and copy constructor of the GameCube class stay in the
// Wii builds except Prime's (30, and Trilogy Prime). Prime Trilogy and Echoes Trilogy each differ
// in objects if this is flipped; the other Wii builds were not compared object by object.
#define RSTL_FINAL_INPUT_ANALOG_THRESHOLDS (!RSTL_PRIME1 || !RSTL_FINAL_INPUT_CONTROLLER_DATA)

// ============================================================================================
// Kyoto/Math
// ============================================================================================

// Corruption's CVector3f: Normalize returns the magnitude and Slerp handles degenerate vectors.
#define RSTL_KYOTO_VECTOR3F_CORRUPTION (RSTL_CORRUPTION)
// CVector3f declares reserved_vector and optional construction policies.
#define RSTL_KYOTO_VECTOR3F_CONTAINER_POLICIES (!RSTL_PRIME1 && !RSTL_CORRUPTION)
// vector<CVector3f> constructs elements through component assignment.
#define RSTL_KYOTO_VECTOR3F_VECTOR_CONSTRUCTION (!RSTL_PRIME1 && RSTL_VERSION != RSTL_G2MEAB)
// CVector3f's binary `+` and `-` read the members on every GameCube-era build; the Wii builds call
// the getters.
#define RSTL_KYOTO_VECTOR3F_MEMBER_ARITHMETIC (RSTL_VERSION < RSTL_R3IJ)
// CVector3f has the component-wise `operator*`.
#define RSTL_KYOTO_VECTOR3F_ELEMENTWISE_MULTIPLY (RSTL_PRIME1 || RSTL_CORRUPTION)
// CVector3d has compound assignment, scalar multiplication and equality operators.
#define RSTL_KYOTO_VECTOR3D_COMPOUND (RSTL_CORRUPTION)
// CVector3i's const `operator[]` returns a reference.
#define RSTL_KYOTO_VECTOR3I_INDEX_REFERENCE (!RSTL_PRIME1 && !RSTL_CORRUPTION)
// CUnitVector3f takes one run-time normalization flag enum instead of per-choice overloads.
#define RSTL_KYOTO_UNIT_VECTOR_FLAG_ENUM (RSTL_CORRUPTION)
// Corruption's CTransform4f: TransformPointArray and FromEulerAngles, and direct field reads.
#define RSTL_KYOTO_TRANSFORM4F_CORRUPTION (RSTL_CORRUPTION)
// Wii Echoes adds each translation component through the matrix fields.
#define RSTL_KYOTO_TRANSFORM4F_DIRECT_ADD_TRANSLATION (!RSTL_PRIME1 && !RSTL_CORRUPTION && RSTL_VERSION >= RSTL_R32J)
// CTransform4f defines Shear.
#define RSTL_KYOTO_TRANSFORM4F_SHEAR (!RSTL_PRIME1 && !RSTL_CORRUPTION)
// CQuaternion::IsValidQuaternion tests finiteness and the squared length in double.
#define RSTL_KYOTO_QUATERNION_VALID_DOUBLE (RSTL_CORRUPTION)
// CNUQuaternion declares trivial construction for rstl containers.
#define RSTL_KYOTO_NUQUATERNION_TRIVIAL_CONSTRUCTION (RSTL_CORRUPTION)
// CPlane declares trivial destruction and reserved_vector push construction.
#define RSTL_KYOTO_PLANE_PUSH_CONSTRUCTION (RSTL_CORRUPTION)
// CPlane::SetCenter takes its point by const reference in Corruption.
#define RSTL_KYOTO_PLANE_CENTER_BY_REFERENCE (RSTL_CORRUPTION)
// CFrustumPlanes passes the far plane's constant straight to CPlane (no local).
#define RSTL_KYOTO_FRUSTUM_FAR_CONSTANT_INLINE (RSTL_CORRUPTION)
// CSphere defines its bounding boxes.
#define RSTL_KYOTO_SPHERE_BOUNDING_BOX (RSTL_CORRUPTION)
// PAL and Japanese GameCube Prime use separate CLineSeg and CTri constructors.
#define RSTL_KYOTO_OUT_OF_LINE_GEOMETRY_CTORS (RSTL_VERSION >= RSTL_GM8P_00 && RSTL_VERSION < RSTL_P2ME)
// Other Prime versions define the triangle constructor inline in the header.
#define RSTL_KYOTO_TRI_CTOR_IN_HEADER (RSTL_PRIME1 && !RSTL_KYOTO_OUT_OF_LINE_GEOMETRY_CTORS)
// CTri declares a copy constructor defined out of line.
#define RSTL_KYOTO_TRI_OUT_OF_LINE_COPY (RSTL_CORRUPTION)

// FLT_MAX as a constant, where libc's FLT_MAX would read __float_max instead.
#define RSTL_FLT_MAX 3.402823466e+38f
// FLT_MAX in shared code: libc's on Corruption, the constant otherwise.
#if RSTL_CORRUPTION
#define RSTL_KYOTO_FLT_MAX FLT_MAX
#else
#define RSTL_KYOTO_FLT_MAX RSTL_FLT_MAX
#endif

// ============================================================================================
// Kyoto/Particles
// ============================================================================================

// Element generator behaviour confined to CElementGen.cpp that the Echoes demo discs lack.
#define RSTL_PARTICLE_ELEMENT_GEN_RETAIL (!RSTL_PRIME1 && !RSTL_ECHOES_DEMO)
// Element generator behaviour confined to CElementGen.cpp that Corruption changed.
#define RSTL_PARTICLE_ELEMENT_GEN_CORRUPTION (RSTL_CORRUPTION)
// `const` on the swoosh record constructor's `active` parameter, which only Echoes declares.
#if RSTL_ECHOES
#define RSTL_PARTICLE_SWOOSH_ACTIVE_CONST const
#else
#define RSTL_PARTICLE_SWOOSH_ACTIVE_CONST
#endif
// Fixed (FXBR/FXBO) and dynamic bounds modes.
#define RSTL_PARTICLE_BOUNDS_MODES (!RSTL_PRIME1 && !RSTL_ECHOES_DEMO)
// Spawn and sorted systems store the child flags enum, not just the OPTS bit.
#define RSTL_PARTICLE_SPAWN_OPTIONAL_FLAGS (!RSTL_ECHOES_DEMO)
// Velocity sources use the scaled emitter translation.
#define RSTL_PARTICLE_VELOCITY_SCALED_TRANSLATION (!RSTL_PRIME1 && !RSTL_ECHOES_DEMO)
// The RDOP description flag.
#define RSTL_PARTICLE_RDOP (!RSTL_PRIME1 && !RSTL_ECHOES_DEMO)
// The angle-sphere offset from the emitter origin is normalized (not Prime or US Echoes).
#define RSTL_PARTICLE_ANGLE_SPHERE_NORMALIZE                                                       \
  (!RSTL_PRIME1 && RSTL_VERSION != RSTL_G2ME && !RSTL_ECHOES_DEMO)
// The AAPH description flag and its generator bit (dropped by Corruption).
#define RSTL_PARTICLE_AAPH (!RSTL_CORRUPTION)
// Description elements Corruption adds (PART ISVF/SVEO/PBDM, ELSC BLDM, SWHC XROT/YROT/ZROT) and
// the generator state they drive.
#define RSTL_PARTICLE_CORRUPTION_ELEMENTS (RSTL_CORRUPTION)
// Swooshes and electrics render through the alpha contexts and lighting modes.
#define RSTL_PARTICLE_ALPHA_CONTEXTS (RSTL_CORRUPTION)
// Color, emitter and swoosh calculations run in a different order.
#define RSTL_PARTICLE_REORDERED_MATH (RSTL_CORRUPTION)
// `const` on the reference that textured electric line strips read their UV start through.
#if RSTL_VERSION == RSTL_G2MEAB
#define RSTL_ELECTRIC_UV_START_CONST
#else
#define RSTL_ELECTRIC_UV_START_CONST const
#endif
// CSpawnSystemKeyframeData default-constructs its empty spawn list.
#define RSTL_PARTICLE_DEFAULT_EMPTY_SPAWNS (RSTL_CORRUPTION)
// Flags read while building real and velocity elements are const locals.
#if RSTL_CORRUPTION
#define RSTL_PARTICLE_FLAG_CONST const
#else
#define RSTL_PARTICLE_FLAG_CONST
#endif
// The generator tracks its emitter's velocity and passes it to new particles.
#define RSTL_PARTICLE_EMITTER_VELOCITY (RSTL_CORRUPTION)
// The model-render state carries the blend mode, set through `SetParticleBlendMode`.
#define RSTL_PARTICLE_MODEL_BLEND_MODE (RSTL_CORRUPTION)
// `GetOrientation`, `GetGlobalScale`, `GetEmitterTime` and `Get4CharId` are out of line, and
// `GetGlobalOrientation` precedes `GetGlobalTranslation` among the inline accessors.
#define RSTL_PARTICLE_GEN_OUT_OF_LINE_ACCESSORS (RSTL_CORRUPTION)
// CParticleData holds only tag, scale and parented mode, read inline.
#define RSTL_KYOTO_PARTICLE_DATA_PROTOTYPE (RSTL_CORRUPTION)
// CParticleGen has an extra word (retail Corruption, and Trilogy without PRIME1 or PRIME2).
#if RSTL_VERSION >= RSTL_RM3E && !RSTL_PRIME1 && !defined(PRIME2)
#define RSTL_KYOTO_PARTICLE_GEN_EXTRA_FIELD 1
#else
#define RSTL_KYOTO_PARTICLE_GEN_EXTRA_FIELD 0
#endif

// ============================================================================================
// Kyoto/Streams
// ============================================================================================

// CInputStream is Prime's abstract block-buffered stream, and CZipInputStream inflates per block.
// The demo discs still use Prime's block-reading input stream.
#define RSTL_KYOTO_BLOCK_INPUT_STREAM (RSTL_PRIME1 || RSTL_ECHOES_DEMO)
// The memory-buffer CInputStream reads char through its typed cursor and short through ReadUint16.
#define RSTL_KYOTO_INPUT_STREAM_TYPED_CURSOR (RSTL_CORRUPTION)
// Prime's COutputStream: the bit shift register (0x7C bytes) and its own pair helper.
#define RSTL_KYOTO_PRIME_OUTPUT_STREAM RSTL_PRIME1
// COutputStream keeps buffers of 64 bytes or fewer in an inline scratch array (not the demo).
#define RSTL_KYOTO_OUTPUT_SCRATCH_BUFFER (RSTL_VERSION != RSTL_GM8EAB_00)
// The bit writer's shift register offset is `volatile`.
#define RSTL_KYOTO_VOLATILE_SHIFT_OFFSET (!RSTL_CORRUPTION)
// Out-of-line 64-bit bit stream reads and writes, low word first.
#define RSTL_KYOTO_PROTO_STREAM_HELPERS (RSTL_CORRUPTION)
// G2MEAB retains the locked-cache allocator tag in CZipSupport. Prime lacks the cache backend.
#define RSTL_KYOTO_ZIP_LOCKED_CACHE (RSTL_VERSION == RSTL_G2MEAB)
// CZipOutputStream has `Finish`, ends deflate in its destructor and checks deflate's result.
#define RSTL_KYOTO_ZIP_OUTPUT_FINISH (RSTL_CORRUPTION)

// ============================================================================================
// Kyoto/Text
// ============================================================================================

// Japanese GameCube Echoes and later builds use a line-spacing override.
#define RSTL_GUI_TEXT_LINE_SPACING (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_G2MJ)

// CGuiTextSupport keeps its buffers in a separately allocated state object.
#define RSTL_GUI_TEXT_BUFFER_STATE (RSTL_CORRUPTION)
// CFont draws with a built-in system font.
#define RSTL_KYOTO_SYSTEM_FONT (RSTL_VERSION == RSTL_G2MEAB)
// CTextRenderBuffer declares its copy constructor, which only CGuiTextSupport defines.
#define RSTL_TEXT_RENDER_BUFFER_COPY_CTOR (RSTL_VERSION == RSTL_G2MEAB)
// CTextRenderBuffer centers each glyph's cell on its advance width.
#define RSTL_TEXT_CENTERED_GLYPHS (RSTL_CORRUPTION || (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_G2MJ))
// CTextExecuteBuffer ranks characters to choose where a word breaks.
#define RSTL_TEXT_WORD_BREAK_RANKS                                                                 \
  (!RSTL_STANDALONE_CORRUPTION && (RSTL_PRIME1 || RSTL_CORRUPTION || RSTL_VERSION < RSTL_G2MJ))
// CTextParser looks up 64-bit asset IDs and reports tags whose asset is missing.
#define RSTL_TEXT_PARSER_OPTIONAL_ASSETS (RSTL_CORRUPTION)
// CRasterFont only loads version 5 fonts and later.
#define RSTL_KYOTO_RASTER_FONT_V5 (RSTL_CORRUPTION)
// CStringTable has reload support
#define RSTL_CSTRINGTABLE_RELOAD_SUPPORT (RSTL_VERSION >= RSTL_GM8P_00)

// CStringTable has name tables
#define RSTL_CSTRINGTABLE_NAME_TABLES (!RSTL_PRIME1)

// ============================================================================================
// WorldFormat
// ============================================================================================

// CCollisionSurface carries 64-bit surface flags (size 0x30) instead of Prime's 32-bit flags (0x28).
#define RSTL_COLLISION_SURFACE_WIDE_FLAGS (!RSTL_PRIME1)
// CCollisionSurface::GetNormal returns the CUnitVector3f converted from the cross product, instead of an
// `AsNormalized` CVector3f.
#define RSTL_COLLISION_SURFACE_UNIT_NORMAL RSTL_PRIME1
// CCollisionEdge::GetVertIndex1/2 return `int` instead of `ushort` (Echoes, not Prime or the prototype).
#define RSTL_COLLISION_EDGE_INT_INDICES (!RSTL_PRIME1 && !RSTL_CORRUPTION)
// CAreaRenderOctTree::Node::GetNodeBounds uses Prime's two-axis table for the XY/XZ/ZX subdivisions.
#define RSTL_RENDER_OCTTREE_PRIME_AXES RSTL_PRIME1
// CCollidableCollisionSurface::GetType precedes SetStaticTableIndex in the Wii builds from R32J on (Echoes R32J,
// R3ME and R3MP and Prime Trilogy), not in the GameCube builds or R3IJ.
#define RSTL_COLLISION_SURFACE_TYPE_FIRST (RSTL_VERSION >= RSTL_R32J)

// ============================================================================================
// Classes shared by the Wii releases
// ============================================================================================

// CTrilogyOptions defaults to the Standard control preset with lock-on free aim (every Metroid Prime
// build and Echoes in Trilogy); Echoes Wii de Asobu defaults to Basic without free aim.
#define RSTL_TRILOGY_OPTIONS_FREE_AIM (RSTL_PRIME1 || RSTL_VERSION >= RSTL_R3ME_00)
// CWiiConnect24::SendScreenshot asks NWC24Check whether the message box is full before encoding
// (Echoes Wii de Asobu); later builds treat a full box as success when the send reports it.
#define RSTL_WIICONNECT24_PRECHECK (RSTL_VERSION == RSTL_R32J)
// Classes that only exist on the Wii, whose headers GameCube Echoes also compiles with different
// sizes, check their size on the Wii only.
#define RSTL_WII_LAYOUT_CHECKS                                                                     \
  (RSTL_VERSION >= RSTL_R32J || (RSTL_VERSION >= RSTL_RM3E && RSTL_VERSION <= RSTL_RM3J))
// The disc carries all of Trilogy, Corruption included, not just the Wii de Asobu releases.
#define RSTL_TRILOGY_DISC (RSTL_VERSION >= RSTL_R3ME_00)
// CSaveRegion's buffer is 2000 bytes in the Wii de Asobu and Trilogy releases, 128 in the others.
#define RSTL_SAVE_REGION_LARGE                                                                     \
  (RSTL_VERSION >= RSTL_R3IJ)
// CHomeButtonMenu can open while blocked when a controller error is being reported.
#define RSTL_HOME_MENU_CONTROLLER_ERROR                                                            \
  (RSTL_VERSION >= RSTL_R3ME_00)

#include "rstl/macros.hpp"
#include "Kyoto/Platform.h"

#endif // _RSTL_VERSIONS_H
