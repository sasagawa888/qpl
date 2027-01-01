#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include "scbm.h"


static int linked_print(int x)
{
    print(x);
    return 0;
}

static int linked_unbind(int x, int th)
{
    unbind(x, th);
    return 0;
}

static int linked_errorcomp(int errnum, int name, int arg)
{
    errorcomp(errnum, name, arg);
    return 0;
}

static int linked_f_complement(int x, int th)
{
    return f_complement(x, NIL, th);
}

char *get_name(int x)
{
    return (GET_NAME(x));
}

struct object {
    void *handle;
    struct object *next;
};

static struct object *current, *retired;
static int registering_library;
static unsigned query_counter;
int linked_atoms = NIL;

/* Shadow an existing library atom without overwriting its function pointer. */
int compiled_atom(char *name)
{
    int index = hash(name);
    int atom = getatom(name, COMP, index);
    if (atom && memq(atom, linked_atoms) != registering_library)
        return atom;
    atom = addatom(name, COMP, index);
    if (!registering_library)
        linked_atoms = cons(atom, linked_atoms);
    return atom;
}

static int unloaded(int args, int rest, int th)
{
    return NO;
}

static void remove_entries(int *head, int atom, int (*key)(int))
{
    int prev = NIL;
    for (int node = *head; node != NIL; node = cdr(node)) {
        if (key(node) != atom)
            prev = node;
        else if (prev == NIL)
            *head = cdr(node);
        else
            SET_CDR(prev, cdr(node));
    }
}

static int builtin_atom(int node) { return cadr(car(node)); }
static int operator_atom(int node) { return caddr(car(node)); }

static void retire_object(void)
{
    while (linked_atoms != NIL) {
        int atom = car(linked_atoms);
        linked_atoms = cdr(linked_atoms);
        SET_SUBR(atom, unloaded); /* Already parsed goals may still refer to it. */
        remove_entries(&builtins, atom, builtin_atom);
        remove_entries(&op_list, atom, operator_atom);
        remove_entries(&cell_hash_table[hash(GET_NAME(atom))], atom, car);
    }
    if (current) {
        current->next = retired;
        retired = current;
        current = NULL;
    }
}

/* consult/1 can run in the continuation of compiled code. */
void close_retired_objects(void)
{
    /* init_repl starts a new query even after a nonlocal exit. */
    ++query_counter;
    while (retired) {
        struct object *old = retired;
        retired = old->next;
        dlclose(old->handle);
        free(old);
    }
}

/* Build a private sequence for a compiled choice point. Both registries
 * are newest first, but the arities of each predicate are already ordered. */
static int predicate_answers(int pred, int target, int th)
{
    int result = NIL;
    if (pred == makesys("n_reconsult_predicate")) {
        if (!wide_variable_p(target) && !atomp(target))
            exception(ILLEGAL_ARGS, makeind("n_reconsult_predicate", 1, th), target, th);
        for (int p = reconsult_list; p != NIL; p = cdr(p))
            result = wcons(car(p), result, th);
    } else {
        if (!indicatorp(target) && !wide_variable_p(target))
            exception(NOT_INDICATOR, makeind("current_predicate", 1, th), target, th);
        for (int p = predicates; p != NIL; p = cdr(p)) {
            int next = result, tail = NIL;
            for (int a = GET_ARITY(car(p)); a != NIL; a = cdr(a)) {
                int item = wlist3(SLASH, car(p), car(a), th);
                int node = wcons(item, next, th);
                if (tail == NIL)
                    result = node;
                else
                    SET_CDR(tail, node);
                tail = node;
            }
        }
    }
    return result;
}

void dynamic_link(int x, int library)
{
    char str[256] = { "./" };
    void *hmod;

    void (*init_f1)(int, fn1);
    void (*init_f2)(int, fn2);
    void (*init_f3)(int, fn3);
    void (*init_f4)(int, fn4);
    void (*init_f5)(int, fn5);
    void (*init_f6)(int, fn6);
    void (*init_f7)(int, fn7);
    void (*init_deftpred)(tpred x);
    void (*init_deftinfix)(tpred x);
    void (*init_tpredicate)(void);
    void (*init_declare)(void);

    if (strstr(GET_NAME(x), "/"))
	strcpy(str, GET_NAME(x));
    else
	strcat(str, GET_NAME(x));

    hmod = dlopen(str, RTLD_NOW | RTLD_LOCAL);
    if (!hmod) {
        fprintf(stderr, "dlopen error: %s\n", dlerror());
        exception(SYSTEM_ERR, makestr("load"), x, 0);
        return;
    }
    init_f1 = dlsym(hmod, "init1");
    init_f2 = dlsym(hmod, "init2");
    init_f3 = dlsym(hmod, "init3");
    init_f4 = dlsym(hmod, "init4");
    init_f5 = dlsym(hmod, "init5");
    init_f6 = dlsym(hmod, "init6");
    init_f7 = dlsym(hmod, "init7");
    init_deftpred = dlsym(hmod, "init_deftpred");
    init_deftinfix = dlsym(hmod, "init_deftinfix");
    init_tpredicate = dlsym(hmod, "init_tpredicate");
    init_declare = dlsym(hmod, "init_declare");

    if (!init_f1 || !init_f2 || !init_f3 || !init_f4 ||
        !init_f5 || !init_f6 || !init_f7 || !init_deftpred ||
        !init_deftinfix || !init_tpredicate || !init_declare) {
        dlclose(hmod);
        exception(SYSTEM_ERR, makestr("load"), x, 0);
        return;
    }
    if (!library) {
        struct object *next = malloc(sizeof(*next));
        if (!next) {
            dlclose(hmod);
            exception(RESOURCE_ERR, makestr("load"), x, 0);
            return;
        }
        next->handle = hmod;
        retire_object();
        current = next;
    }

    void (*init_heap)(cell *) = dlsym(hmod, "init_heap");
    if (init_heap) {
        init_heap(heap);
        void (*init_bounds)(int, int) = dlsym(hmod, "init_term_bounds");
        if (init_bounds)
            init_bounds(cell_size, variant_max);
    }

    void (*init_state)(const int *, int *, int *, int *) =
        dlsym(hmod, "init_thread_state");
    if (init_state)
        init_state(sp, wp, ac, proof);

    void (*init_query)(const unsigned *) = dlsym(hmod, "init_query_counter");
    if (init_query)
        init_query(&query_counter);
    void (*init_variants)(int (*)[THREADSIZE]) = dlsym(hmod, "init_variant_table");
    if (init_variants)
        init_variants(variant);

    void (*init_limits)(const int *) = dlsym(hmod, "init_work_limits");
    if (init_limits)
        init_limits(wp_max);

    /* Older compiled modules only use the regular dereference entry. */
    void (*init_tail)(int (*)(int, int)) = dlsym(hmod, "init_deref_tail");
    if (init_tail)
        init_tail(deref_tail);

    void (*init_answers)(int (*)(int, int, int)) =
        dlsym(hmod, "init_predicate_answers");
    if (init_answers)
        init_answers(predicate_answers);

    //argument-1 type
    init_f1(CAR_IDX, car);
    init_f1(CDR_IDX, cdr);
    init_f1(PRINT_IDX, linked_print);
    init_f1(LENGTH_IDX, length);
    init_f1(LISTP_IDX, listp);
    init_f1(STRUCTUREP_IDX, structurep);
    init_f1(VARIABLEP_IDX, variablep);
    init_f1(GET_SP_IDX, get_sp);
    init_f1(GET_WP_IDX, get_wp);
    init_f1(GET_AC_IDX, get_ac);
    init_f1(INC_PROOF_IDX, inc_proof);
    init_f1(MAKEVARIANT_IDX, makevariant);
    init_f1(RANDOM_IDX, f_random);
    init_f1(ADD_DYNAMIC_IDX, add_dynamic);
    init_f1(BIGX_TO_PARMANENT_IDX, bigx_to_parmanent);
    init_f1(ARITY_COUNT_IDX, arity_count);
    init_f1(GET_PROP_IDX, get_prop);
    init_f1(GET_PRED_IDX, get_pred);
    init_f1(GET_ARG_IDX, get_arg);

    
    //argument-2 type
    init_f2(CONS_IDX, cons);
    init_f2(NUMEQP_IDX, numeqp);
    init_f2(SMALLERP_IDX, smallerp);
    init_f2(EQSMALLERP_IDX, eqsmallerp);
    init_f2(GREATERP_IDX, greaterp);
    init_f2(EQGREATERP_IDX, eqgreaterp);
    init_f2(LISTCONS_IDX, listcons);
    init_f2(SET_CDR_IDX, set_cdr);
    init_f2(NTH_IDX, nth);
    init_f2(UNBIND_IDX, linked_unbind);
    init_f2(SET_WP_IDX, set_wp);
    init_f2(SET_AC_IDX, set_ac);
    init_f2(DEREF_IDX, deref);
    init_f2(SIN_IDX, f_sin);
    init_f2(ASIN_IDX, f_asin);
    init_f2(COS_IDX, f_cos);
    init_f2(ACOS_IDX, f_acos);
    init_f2(TAN_IDX, f_tan);
    init_f2(ATAN_IDX, f_atan);
    init_f2(EXP_IDX, f_exp);
    init_f2(LOG_IDX, f_log);
    init_f2(LN_IDX, f_ln);
    init_f2(RANDI_IDX, f_randi);
    init_f2(SQRT_IDX, f_sqrt);
    init_f2(INTEGER_IDX, f_integer);
    init_f2(ABS_IDX, f_abs);
    init_f2(COMPLEMENT_IDX, linked_f_complement);
    init_f2(UNIFY_NIL_IDX, unify_nil);
    init_f2(SET_PROOF_IDX, set_proof);
    init_f2(CLAUSE_WITH_ARITY_IDX, clause_with_arity);
    


    //argument-3
    init_f3(LIST3_IDX, list3);
    init_f3(ERRORCOMP_IDX, linked_errorcomp);
    init_f3(WLISTCONS_IDX, wlistcons);
    init_f3(UNIFY_IDX, unify_gen);
    init_f3(UNIFY_PAIR_IDX, unify_pair);
    init_f3(UNIFY_VAR_IDX, unify_var);
    init_f3(UNIFY_INT_IDX, unify_int);
    init_f3(UNIFY_LONG_IDX, unify_long);
    init_f3(UNIFY_BIG_IDX, unify_big);
    init_f3(UNIFY_STR_IDX, unify_str);
    init_f3(UNIFY_ATOM_IDX, unify_atom);
    init_f3(PROVE_ALL_IDX, prove_all);
    init_f3(WCONS_IDX, wcons);
    init_f3(WLIST2_IDX, wlist2);
    init_f3(PLUS_IDX, f_plus);
    init_f3(MINUS_IDX, f_minus);
    init_f3(MULT_IDX, f_mult);
    init_f3(DIVIDE_IDX, f_divide);
    init_f3(MOD_IDX, f_mod);
    init_f3(EXPT_IDX, f_expt);
    init_f3(LEFTSHIFT_IDX, f_leftshift);
    init_f3(RIGHTSHIFT_IDX, f_rightshift);
    init_f3(LOGICALAND_IDX, f_logicaland);
    init_f3(LOGICALOR_IDX, f_logicalor);
    init_f3(XOR_IDX, f_xor);
    init_f3(ROUND_IDX, f_round);
    init_f3(DIV_IDX, f_div);
    init_f3(CALL_DET_IDX, call_det);
    

    //argument-1 string type
    init_f4(MAKECONST_IDX, makeconst);
    init_f4(MAKEPRED_IDX, makepred);
    init_f4(MAKEVAR_IDX, makevar);
    init_f4(MAKEANONY_IDX, makeanony);
    init_f4(MAKESTRFLT_IDX, makestrflt);
    init_f4(MAKECOMP_IDX, makecomp);
    init_f4(MAKESYS_IDX, makesys);
    init_f4(MAKEOPE_IDX, makeope);
    init_f4(MAKEUSER_IDX, makeuser);
    init_f4(MAKESTRLONG_IDX, makestrlong);
    init_f4(MAKEBIGX_IDX, makebigx);
    init_f4(MAKESTR_IDX, makestr);
    init_f4(MAKEFUNC_IDX, makefunc);

    /* argument 4 */
    init_f5(CALLSUBR_IDX, callsubr);
    init_f5(WLIST3_IDX, wlist3);
    

    /* argument-1 return char* */
    init_f6(GETNAME_IDX, get_name);

    /* argument-1 return double */
    init_f7(GET_FLT_IDX, get_flt);

    init_deftpred(defcompiled);
    init_deftinfix(definfixcomp);
    registering_library = library;
    init_tpredicate();
    registering_library = 0;
    init_declare();
    link_flag = 1;
    return;
}
