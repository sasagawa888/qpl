#include "jump.h"
#include <assert.h>

int main(void)
{
    QFrame q;
    Qinit(&q);
    CELL x = {Q_VAR, 0}, y = {Q_VAR, 1};
    CELL one = {Q_INT, 1}, two = {Q_INT, 2}, nil = {Q_ATM, NIL};
    CELL a = {Q_LIS, 0}, b = {Q_LIS, 2};
    CELL cells[] = {x, one, two, nil};
    q.work_area = cells;
    q.wp = 4;
    q.ac = 2;
    assert(Qunify_gen(y, b, &q, 0) == YES);
    assert(Qtag(q.var_area[1]) == Q_LIS && q.var_area[1].entity == 2);
    int saved = q.sp;
    assert(Qunify_gen(a, y, &q, 0) == NO);
    assert(Qderef(x, &q).entity == 2);
    Qunbind(saved, &q);
    assert(Qtag(Qderef(x, &q)) == Q_VAR);
    assert(Qtag(Qderef(y, &q)) == Q_LIS);
    cells[1] = nil;
    assert(Qunify_gen(a, y, &q, 0) == YES);
    Qunbind(0, &q);
    assert(Qunify_gen(x, y, &q, 0) == YES);
    assert(Qunify_gen(x, one, &q, 0) == YES);
    assert(Qunify_gen(y, two, &q, 0) == NO);
    assert(Qunify_gen((CELL){Q_ANON, 0}, two, &q, 0) == YES);
    Qunbind(0, &q);
    assert(q.sp == 0 && q.wp == 4);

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
    return 0;
}
