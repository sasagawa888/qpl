#define Q_WORKSIZE 40000 /* Two disjoint 10,000-element lists. */
#include "jump.h"
#include <pthread.h>
#include <assert.h>

static void check_first_shape(void)
{
    cell heap[260] = {0};
    int variants[3][THREADSIZE] = {0};
    int ac[THREADSIZE] = {0};
    init_heap(heap);
    init_term_bounds(260, 263);
    init_thread_state(NULL, NULL, ac, NULL);
    init_variant_table(variants);
    heap[1].tag = SINGLE;
    heap[1].aux = SIMP;
    heap[1].name = "f";
    heap[2].tag = STRUCT;
    heap[2].val.car.intnum = 1;
    heap[2].val.cdr.intnum = 3;
    heap[259].tag = SINGLE;
    heap[259].aux = VAR;
    heap[259].val.car.intnum = UNBIND;
    variants[1][0] = UNBIND;
    assert(Qfirst_shape(261, 0) == -1);
    assert(Qfirst_shape(259, 0) == -1);
    heap[259].aux = ANONY;
    assert(Qfirst_shape(259, 0) == -1);
    assert(Qfirst_shape(1, 0) == 0);
    assert(Qfirst_shape(Jmakeint(-1), 0) == 0);
    variants[1][0] = 262;
    variants[2][0] = 2;
    for (int n = 1; n <= 256; ++n) {
        heap[n + 2].tag = STRUCT;
        if (n > 1)
            heap[n + 1].val.cdr.intnum = n + 2;
        assert(Qfirst_shape(261, 0) == (n < 256 ? 'f' * 256 + n : -1));
    }
}

static int check_nil_tail(int x, int th)
{
    assert(th == 0);
    return x == NIL ? YES : NO;
}

static int check_list_ref(int x, int y, int th)
{
    assert(th == 0);
    if (y == 6)
        return x == 2 ? YES : NO;
    assert(y == 7);
    return x == 3 ? YES : NO;
}

static int check_equal_leaf(int x, int y, int th)
{
    assert(th == 0);
    return x == y ? YES : NO;
}

/* Match [f(g(1))] in place, without any SCBM allocation callbacks. */
static void check_compound_list(void)
{
    cell heap[8] = {0};
    int variants[2][THREADSIZE] = {0};
    init_heap(heap);
    init_term_bounds(8, 10);
    init_variant_table(variants);
    f2[UNIFY_NIL_IDX] = check_nil_tail;
    f3[UNIFY_IDX] = check_equal_leaf;
    for (int i = 3; i <= 7; ++i)
        heap[i].tag = STRUCT;
    heap[3].aux = LIST;
    heap[3].val.car.intnum = 4;
    heap[4].val.car.intnum = 1;
    heap[4].val.cdr.intnum = 5;
    heap[5].val.car.intnum = 6;
    heap[6].val.car.intnum = 2;
    heap[6].val.cdr.intnum = 7;
    heap[7].val.car.intnum = Jmakeint(1);
    const CELL pattern[] = {
        {Q_IDX, 1}, {Q_FUN | (1u << 8), 1}, {Q_IDX, 3},
        {Q_FUN | (1u << 8), 2}, {Q_INT, 1}
    };
    assert(Qmatch_scalar_list(3, pattern, 1, 0) == YES);
    heap[7].val.car.intnum = Jmakeint(2);
    assert(Qmatch_scalar_list(3, pattern, 1, 0) == NO);
}

/* A nested pattern may contain a long flat spine. Neither building nor
   matching that spine should recurse once per element. */
static void check_nested_list(void)
{
    enum { n = 10000 };
    static CELL area[2 * n + 1];
    static cell heap[n + 2];
    int wp[] = {1}, limit[] = {n + 2};
    int variants[2][THREADSIZE] = {0};
    init_heap(heap);
    init_term_bounds(n + 2, n + 4);
    init_variant_table(variants);
    init_thread_state(NULL, wp, NULL, NULL);
    init_work_limits(limit);
    for (int i = 0; i < n; ++i) {
        area[2 * i] = (CELL){Q_LIS, 2 * i + 1};
        area[2 * i + 1] = (CELL){Q_INT, i};
    }
    area[2 * n] = (CELL){Q_ATM, NIL};
    int list = Qbuild_pattern_value(area, area[0], 0);
    assert(wp[0] == n + 1 && Jcar(list) == Jmakeint(0));
    assert(Qmatch_pattern_value(list, area, area[0], 0) == YES);
    area[2 * n - 1].entity = -1;
    assert(Qmatch_pattern_value(list, area, area[0], 0) == NO);
    assert(wp[0] == n + 1);
}

static int check_runtime_leaf(int x, int y, int th)
{
    assert(x == 4 && th == 0);
    return y == Jmakeint(1) || y == 3 ? YES : NO;
}

static void check_long_pair(void)
{
    enum { length = Q_WORKSIZE / 4, offset = 2 * length };
    CELL *area = work_area[0];
    QMark base = Qsave(0);
    Qwp[0] = 2 * offset;
    Qfresh(0);
    for (int i = 0; i < 2 * offset; i += 2) {
        area[i] = (CELL){Q_INT, i % offset};
        area[i + 1] = (i + 2) % offset == 0
            ? (CELL){Q_ATM, NIL} : (CELL){Q_LIS, i + 2};
    }
    CELL first = {Q_LIS, 0}, second = {Q_LIS, offset};
    /* An already bound tail must not add a new trail entry. */
    assert(Qunify_var(area[offset + 1], (CELL){Q_VAR, 0}, 0) == YES);
    area[offset + 1] = (CELL){Q_VAR, 0};
    assert(Qunify_pair(first, second, 0) == YES && Qsp[0] == 1);
    area[2 * offset - 2].entity = -1;
    assert(Qunify_pair(first, second, 0) == NO && Qsp[0] == 1);
    Qrestore(base, 0);
}

static pthread_barrier_t ready;

static void *check_thread(void *arg)
{
    int th = *(int *)arg;
    QMark base = Qenter(th);
    CELL x = Qfresh(th);
    CELL list = Qcons_cell(x, (CELL){Q_ATM, NIL}, th);
    assert(Qunify_int(x, 100 + th, th) == YES);
    pthread_barrier_wait(&ready);
    QMark inner = Qsave(th);
    CELL y = Qfresh(th);
    CELL second = Qcons_cell(y, (CELL){Q_ATM, NIL}, th);
    assert(Qunify_pair(list, second, th) == YES);
    assert(Qderef(y, th).entity == 100 + th);
    Qrestore(inner, th);
    assert(Qwp[th] == 2 && Qac[th] == 1 && Qsp[th] == 1);
    assert(Qderef(x, th).entity == 100 + th);
    Qrestore(base, th);
    assert(!Qwp[th] && !Qac[th] && !Qsp[th]);
    return NULL;
}

static void check_threads(void)
{
    int ids[] = {0, 1};
    pthread_t threads[2];
    assert(pthread_barrier_init(&ready, NULL, 2) == 0);
    for (int i = 0; i < 2; ++i)
        assert(pthread_create(&threads[i], NULL, check_thread, &ids[i]) == 0);
    for (int i = 0; i < 2; ++i)
        assert(pthread_join(threads[i], NULL) == 0);
    pthread_barrier_destroy(&ready);

    /* Simulate a query aborted without running its epilogue. */
    static unsigned query;
    init_query_counter(&query);
    assert(Qunify_int(Qfresh(0), 42, 0) == YES);
    ++query;
    QMark base = Qenter(0);
    assert(!base.wp && !base.ac && !base.sp);
    assert(Qtag(Qderef(Qfresh(0), 0)) == Q_VAR);
    Qrestore(base, 0);
}

int main(void)
{
    check_threads();
    check_long_pair();

    CELL x = Qfresh(0), y = Qfresh(0);
    CELL one = {Q_INT, 1}, two = {Q_INT, 2}, nil = {Q_ATM, NIL};
    CELL a = {Q_LIS, 0}, b = {Q_LIS, 2};
    CELL *cells = work_area[0];
    memcpy(cells, (CELL[]){x, one, two, nil}, 4 * sizeof(CELL));
    Qwp[0] = 4;
    assert(Qunify_pair(nil, a, 0) == NO);
    assert(Qunify_pair((CELL){Q_ANON, 0}, a, 0) == YES);
    assert(Qunify_pair(y, b, 0) == YES);
    assert(Qunify_pair(a, b, 0) == NO && Qsp[0] == 2);
    Qunbind(1, 0);
    assert(Qtag(Qderef(x, 0)) == Q_VAR && Qderef(y, 0).entity == b.entity);
    Qunbind(0, 0);
    cells[1] = y;
    assert(Qunify_pair(b, a, 0) == YES);
    assert(Qderef(x, 0).entity == 2 && Qtag(Qderef(y, 0)) == Q_ATM);
    Qunbind(0, 0);
    cells[1] = one;
    assert(Qunify_var(x, x, 0) == YES && Qsp[0] == 0);
    assert(Qunify_var(x, y, 0) == YES && local_stack[0][0] == y.entity);
    assert(Qunify_var(y, x, 0) == YES && Qsp[0] == 1);
    assert(Qunify_var(one, y, 0) == YES);
    assert(Qunify_var(two, x, 0) == NO && Qsp[0] == 2);
    Qunbind(1, 0);
    assert(Qtag(Qderef(y, 0)) == Q_VAR && Qderef(y, 0).entity == x.entity);
    Qunbind(0, 0);
    assert(Qunify_int(one, 1, 0) == YES);
    assert(Qunify_int(nil, 0, 0) == NO);
    assert(Qunify_int((CELL){Q_ANON, 0}, 1, 0) == YES);
    assert(Qunify_int(x, -42, 0) == YES);
    assert(Qunify_int(x, -42, 0) == YES && Qsp[0] == 1);
    assert(Qunify_int(x, 42, 0) == NO);
    Qunbind(0, 0);
    assert(Qtag(Qderef(x, 0)) == Q_VAR);
    assert(Qunify_nil(nil, 0) == YES);
    assert(Qunify_nil((CELL){Q_ANON, 0}, 0) == YES);
    assert(Qunify_nil((CELL){Q_ATM, 1}, 0) == NO);
    assert(Qunify_nil((CELL){Q_INT, 0}, 0) == NO);
    assert(Qunify_nil(a, 0) == NO);
    assert(Qsp[0] == 0);
    assert(Qunify_gen(x, y, 0) == YES);
    assert(Qunify_nil(y, 0) == YES);
    assert(Qtag(Qderef(x, 0)) == Q_ATM && Qderef(x, 0).entity == NIL);
    assert(Qunify_nil(y, 0) == YES && Qsp[0] == 2);
    Qunbind(1, 0);
    assert(Qtag(Qderef(y, 0)) == Q_VAR && Qderef(y, 0).entity == x.entity);
    Qunbind(0, 0);
    assert(Qunify_gen(y, b, 0) == YES);
    assert(Qunify_nil(y, 0) == NO && Qsp[0] == 1);
    assert(Qtag(var_area[0][1]) == Q_LIS && var_area[0][1].entity == 2);
    int saved = Qsp[0];
    assert(Qunify_gen(a, y, 0) == NO);
    assert(Qderef(x, 0).entity == 2);
    Qunbind(saved, 0);
    assert(Qtag(Qderef(x, 0)) == Q_VAR);
    assert(Qtag(Qderef(y, 0)) == Q_LIS);
    cells[1] = nil;
    assert(Qunify_gen(a, y, 0) == YES);
    Qunbind(0, 0);
    assert(Qunify_gen(x, y, 0) == YES);
    assert(Qunify_gen(x, one, 0) == YES);
    assert(Qunify_gen(y, two, 0) == NO);
    assert(Qunify_gen((CELL){Q_ANON, 0}, two, 0) == YES);
    Qunbind(0, 0);
    assert(Qsp[0] == 0 && Qwp[0] == 4);

    /* A variable chain ending in a compound must return the original cell.
       No runtime dereference or allocation callbacks are installed here. */
    cell terms[4] = {0};
    int variants[3][THREADSIZE] = {0};
    int ac[THREADSIZE] = {0};
    init_heap(terms);
    init_term_bounds(4, 7);
    init_thread_state(NULL, NULL, ac, NULL);
    init_variant_table(variants);
    terms[1].tag = SINGLE;
    terms[1].aux = VAR;
    terms[1].val.car.intnum = 6;
    terms[2].tag = STRUCT;
    variants[1][0] = 1;
    variants[2][0] = 2;
    assert(Qfollow_binding(5, 0) == 2);
    variants[2][0] = UNBIND;
    assert(Qfollow_binding(5, 0) == 6);
    terms[1].val.car.intnum = UNBIND;
    assert(Qfollow_binding(5, 0) == 1);

    /* These matches must finish without calling the runtime allocator. */
    const CELL pattern[] = {{Q_FUN | (1u << 8), 3}, {Q_INT, 1}};
    terms[3].tag = SINGLE;
    terms[3].aux = SIMP;
    assert(Qmatch_compound(3, pattern, 0, 0) == NO);
    assert(Qmatch_compound(Jmakeint(1), pattern, 0, 0) == NO);
    assert(Qmatch_compound(-1, pattern, 0, 0) == NO);
    terms[1].val.car.intnum = 3;
    assert(Qmatch_compound(5, pattern, 0, 0) == NO);
    terms[3].aux = ANONY;
    assert(Qmatch_compound(5, pattern, 0, 0) == YES);

    /* f(g(X), X) against f(g(1), 2), then f(g(1), 1). */
    cell symbols[5] = {0};
    init_heap(symbols);
    init_term_bounds(5, 8);
    for (int i = 1; i <= 3; ++i) {
        symbols[i].tag = SINGLE;
        symbols[i].aux = SIMP;
        symbols[i].name = i == 2 ? "g" : "f";
    }
    assert(Qunify_atom(one, 1, 0) == NO);
    assert(Qunify_atom((CELL){Q_ATM, 3}, 1, 0) == YES);
    assert(Qunify_atom(x, 1, 0) == YES);
    assert(Qunify_atom(x, 3, 0) == YES);
    assert(Qunify_atom(x, 2, 0) == NO && Qsp[0] == 1);
    Qunbind(0, 0);

    /* Different symbol cells for f must match without allocating a list. */
    f2[UNIFY_NIL_IDX] = check_nil_tail;
    symbols[4].tag = STRUCT;
    symbols[4].aux = LIST;
    symbols[4].val.car.intnum = 3;
    symbols[4].val.cdr.intnum = NIL;
    const CELL literal[] = {{Q_ATM, 1}};
    assert(Qmatch_scalar_list(4, literal, 1, 0) == YES);
    symbols[4].val.car.intnum = 2;
    assert(Qmatch_scalar_list(4, literal, 1, 0) == NO);
    /* The head and improper tail go to SCBM without building any conses. */
    f3[UNIFY_IDX] = check_list_ref;
    const CELL ref[] = {{Q_REF, 6}};
    symbols[4].val.cdr.intnum = 3;
    assert(Qmatch_open_list(4, ref, 1, 7, 0) == YES);
    symbols[4].val.cdr.intnum = NIL;
    assert(Qmatch_open_list(4, ref, 1, 7, 0) == NO);
    assert(Qmatch_scalar_list(4, ref, 1, 0) == YES);
    CELL left = {Q_IDX, 0}, right = {Q_IDX, 5};
    CELL *funs = work_area[0];
    CELL initial[] = {
        {Q_FUN | (2u << 8), 1}, {Q_IDX, 3}, x,
        {Q_FUN | (1u << 8), 2}, x,
        {Q_FUN | (2u << 8), 3}, {Q_IDX, 8}, two,
        {Q_FUN | (1u << 8), 2}, one
    };
    memcpy(funs, initial, sizeof(initial));
    Qwp[0] = 10;
    assert(Qunify_fun(one, right, 0) == NO);
    assert(Qunify_fun((CELL){Q_ANON, 0}, right, 0) == YES);
    assert(Qunify_fun(y, left, 0) == YES);
    assert(Qunify_fun(y, right, 0) == NO);
    assert(Qsp[0] == 2 && Qderef(x, 0).entity == 1);
    Qunbind(1, 0);
    assert(Qtag(Qderef(x, 0)) == Q_VAR && Qtag(Qderef(y, 0)) == Q_IDX);
    funs[7] = one;
    assert(Qunify_gen(right, y, 0) == YES);
    Qunbind(0, 0);
    funs[5].entity = 2;
    assert(Qunify_fun(left, right, 0) == NO && Qsp[0] == 0);
    funs[5] = (CELL){Q_FUN | (1u << 8), 1};
    assert(Qunify_fun(left, right, 0) == NO && Qsp[0] == 0);
    f3[UNIFY_IDX] = check_runtime_leaf;
    funs[4] = (CELL){Q_REF, 4};
    assert(Qunify_atom(funs[4], 3, 0) == YES);
    assert(Qunify_atom(funs[4], 1, 0) == NO);
    assert(Qunify_int(funs[4], 1, 0) == YES);
    assert(Qunify_int(funs[4], 3, 0) == NO);
    assert(Qunify_gen(funs[1], funs[6], 0) == YES);
    funs[9] = two;
    assert(Qunify_gen(funs[1], funs[6], 0) == NO);
    f3[UNIFY_IDX] = check_equal_leaf;
    assert(Qunify_nil((CELL){Q_REF, NIL}, 0) == YES);
    assert(Qunify_nil((CELL){Q_REF, 1}, 0) == NO);
    check_compound_list();
    check_nested_list();
    check_first_shape();
    return 0;
}
