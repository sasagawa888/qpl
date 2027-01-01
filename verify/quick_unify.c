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
    return 0;
}
