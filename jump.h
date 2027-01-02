#include <setjmp.h>
#include <stdio.h>
#include "scbm.h"

#define INT_FLAG    1073741824 //#b1000000000000000000000000000000
#define INT_MASK    1073741823 //#b0111111111111111111111111111111

static fn1 f1[NUM_FN1S];
static fn2 f2[NUM_FN2S];
static fn3 f3[NUM_FN3S];
static fn4 f4[NUM_FN4S];
static fn5 f5[NUM_FN5S];
static fn6 f6[NUM_FN6S];
static fn7 f7[NUM_FN7S];
tpred deftpred;
tpred deftinfix;

static int dynamic_clause;

void init1(int n, fn1 x){
    f1[n] = x;
}

void init2(int n, fn2 x){
    f2[n] = x;
}

void init3(int n, fn3 x){
    f3[n] = x;
}

void init4(int n, fn4 x){
    f4[n] = x;
}

void init5(int n, fn5 x){
    f5[n] = x;
}

void init6(int n, fn6 x){
    f6[n] = x;
}

void init7(int n, fn7 x){
    f7[n] = x;
}


//for define compiled builtin predicate
void init_deftpred(tpred x){
    deftpred = x;
}

//for define infix compiled builtin predicate
void init_deftinfix(tpred x){
    deftinfix = x;
}


/* Older loaders leave this unset and use the function tables. */
static cell *Jheap;

void init_heap(cell *base) {
    Jheap = base;
}

static inline int Jcar(int x) {
    if (Jheap) return Jheap[x].val.car.intnum;
    return f1[CAR_IDX](x);
}

static inline int Jcdr(int x) {
    if (Jheap) return Jheap[x].val.cdr.intnum;
    return f1[CDR_IDX](x);
}

static inline int Jcadr(int x) {
    return Jcar(Jcdr(x));
}

static inline int Jcaddr(int x) {
    return Jcar(Jcdr(Jcdr(x)));
}

static inline int Jprint(int x) {
    return f1[PRINT_IDX](x);
}


static int Jmakeint(int num)
{
    if (num >= 0)
	return (INT_FLAG | num);
    else
	return (num);
}

static inline int Jlength(int x) {
    return f1[LENGTH_IDX](x);
}


static inline int Jget_int(int x) {
    return x >= 0 ? (x & INT_MASK) : x;
}

static inline int Jrandom(int th) {
    return f1[RANDOM_IDX](th);
}



/* Optional bounds for loaders that support inline term classification. */
static int Jcell_size, Jvariant_max;

void init_term_bounds(int cells, int variants) {
    Jcell_size = cells;
    Jvariant_max = variants;
}

static inline int Jincell(int x) {
    return x >= 0 && x < Jcell_size;
}

static inline int Jstructurep(int x) {
    if (!Jcell_size) return f1[STRUCTUREP_IDX](x);
    return Jincell(x) && (x == NIL || Jheap[x].tag == STRUCT);
}

static inline int Jlistp(int x) {
    if (!Jcell_size) return f1[LISTP_IDX](x);
    return x == NIL || (Jstructurep(x) && Jheap[x].aux == LIST);
}

static inline int Jvariablep(int x) {
    return f1[VARIABLEP_IDX](x);
}

static inline int Jatomp(int x) {
    return x == NIL || (Jincell(x) && Jheap[x].tag == SINGLE &&
        Jheap[x].aux != VAR && Jheap[x].aux != ANONY);
}

/* Keep the runtime proof counter separate from the module's proof[]. */
static const int *Jsp;
static int *Jwp, *Jac, *Jruntime_proof;

void init_thread_state(const int *stack, int *work, int *alpha, int *counter) {
    Jsp = stack;
    Jwp = work;
    Jac = alpha;
    Jruntime_proof = counter;
}

static inline int Jget_sp(int th) {
    return Jsp ? Jsp[th] : f1[GET_SP_IDX](th);
}

static inline int Jget_wp(int th) {
    return Jwp ? Jwp[th] : f1[GET_WP_IDX](th);
}

static inline int Jget_ac(int th) {
    return Jac ? Jac[th] : f1[GET_AC_IDX](th);
}

static inline int Jinc_proof(int th) {
    if (!Jruntime_proof) return f1[INC_PROOF_IDX](th);
    Jruntime_proof[th]++;
    return YES;
}

static int (*Jvariant)[THREADSIZE];

void init_variant_table(int (*table)[THREADSIZE]) {
    if (Jac && Jcell_size) Jvariant = table;
}

static inline int Jmakevariant(int th) {
    if (!Jvariant) return f1[MAKEVARIANT_IDX](th);
    int addr = Jac[th];
    /* The runtime raises RESOURCE_ERR when the increment reaches the limit. */
    if (addr >= Jvariant_max - 1) return f1[MAKEVARIANT_IDX](th);
    Jvariant[addr - Jcell_size][th] = UNBIND;
    Jac[th] = addr + 1;
    return addr;
}


static inline int Jadd_dynamic(int x) {
    return f1[ADD_DYNAMIC_IDX](x);
}

static inline int Jbigx_to_parmanent(int x) {
    return f1[BIGX_TO_PARMANENT_IDX](x);
}

static inline int Jarity_count(int x) {
    if (Jheap && Jheap[x].arity != UNBIND) return Jheap[x].arity;
    return f1[ARITY_COUNT_IDX](x);
}


static inline int Jget_prop(x) {
    return f1[GET_PROP_IDX](x);
}

static inline int Jget_pred(int x) {
    if (Jcell_size) return Jatomp(x) ? x : Jcar(x);
    return f1[GET_PRED_IDX](x);
}

static inline int Jget_arg(int x) {
    if (Jcell_size) return Jatomp(x) ? NIL : Jcdr(x);
    return f1[GET_ARG_IDX](x);
}




static inline int Jcons(int x, int y) {
    return f2[CONS_IDX](x, y);
}


static inline int Jnumeqp(int x, int y) {
    return f2[NUMEQP_IDX](x, y);
}

static inline int Jsmallerp(int x, int y) {
    return f2[SMALLERP_IDX](x, y);
}

static inline int Jeqsmallerp(int x, int y) {
    return f2[EQSMALLERP_IDX](x, y);
}

static inline int Jgreaterp(int x, int y) {
    return f2[GREATERP_IDX](x, y);
}

static inline int Jeqgreaterp(int x, int y) {
    return f2[EQGREATERP_IDX](x, y);
}


static inline int Jlistcons(int x, int y) {
    return f2[LISTCONS_IDX](x, y);
}

static inline int Jset_cdr(int x, int y) {
    if (!Jheap) return f2[SET_CDR_IDX](x, y);
    Jheap[x].val.cdr.intnum = y;
    return x;
}


static inline int Jnth(int x, int y) {
    if (!Jheap) return f2[NTH_IDX](x, y);
    while (x != NIL) {
        if (y == 1) return Jcar(x);
        x = Jcdr(x);
        y--;
    }
    return NIL;
}

static inline int Junbind(int x, int th) {
    return f2[UNBIND_IDX](x, th);
}

static inline int Jset_wp(int x, int th) {
    if (!Jwp) return f2[SET_WP_IDX](x, th);
    Jwp[th] = x;
    return 0;
}

static inline int Jset_ac(int x, int th) {
    if (!Jac) return f2[SET_AC_IDX](x, th);
    Jac[th] = x;
    return 0;
}

static fn2 tail_deref;

void init_deref_tail(fn2 fn) {
    tail_deref = fn;
}

static inline int Jderef_tail(int x, int th) {
    return (tail_deref ? tail_deref : f2[DEREF_IDX])(x, th);
}

static inline int Jderef(int x, int th) {
    if (Jvariant && x > Jcell_size && x < Jvariant_max) {
        int value = Jvariant[x - Jcell_size][th];
        if (value >= INT_FLAG) return value;
    }
    return f2[DEREF_IDX](x,th);
}

static const int *Jwp_max;

void init_work_limits(const int *limits) {
    if (Jheap && Jwp) Jwp_max = limits;
}

/* wcons raises an exception when the incremented wp reaches wp_max.
   Let the runtime handle the entire call if any cell would hit the limit. */
static inline int Jwork_available(int th, int count) {
    return Jwp_max && Jwp[th] + count < Jwp_max[th];
}

static inline int Jinit_work_cell(int addr, int x, int y, int aux) {
    cell *c = &Jheap[addr];
    c->tag = STRUCT;
    c->val.car.intnum = x;
    c->val.cdr.intnum = y;
    c->aux = aux;
    c->arity = UNBIND;
    return addr;
}

static inline int Jwork_cell(int x, int y, int aux, int th) {
    return Jinit_work_cell(Jwp[th]++, x, y, aux);
}

static inline int Jsin(int x, int th) {
    return f2[SIN_IDX](x, th);
}

static inline int Jasin(int x, int th) {
    return f2[ASIN_IDX](x, th);
}

static inline int Jcos(int x, int th) {
    return f2[COS_IDX](x, th);
}

static inline int Jacos(int x, int th) {
    return f2[ACOS_IDX](x, th);
}

static inline int Jtan(int x, int th) {
    return f2[TAN_IDX](x, th);
}

static inline int Jatan(int x, int th) {
    return f2[ATAN_IDX](x, th);
}

static inline int Jexp(int x, int th) {
    return f2[EXP_IDX](x, th);
}

static inline int Jlog(int x, int th) {
    return f2[LOG_IDX](x, th);
}

static inline int Jln(int x, int th) {
    return f2[LN_IDX](x, th);
}

static inline int Jrandi(int x, int th) {
    return f2[RANDI_IDX](x, th);
}


static inline int Jsqrt(int x, int th) {
    return f2[SQRT_IDX](x, th);
}


static inline int Jinteger(int x, int th) {
    return f2[INTEGER_IDX](x, th);
}

static inline int Jabs(int x, int th) {
    return f2[ABS_IDX](x, th);
}

static inline int Jcomplement(int x, int th) {
    return f2[COMPLEMENT_IDX](x, th);
}

static inline int Junify_nil(int x, int th) {
    return f2[UNIFY_NIL_IDX](x, th);
}


static inline int Jset_proof(int x, int th) {
    if (!Jruntime_proof) return f2[SET_PROOF_IDX](x, th);
    Jruntime_proof[th] = x;
    return 1;
}


static inline int Jclause_with_arity(int x, int n) {
    return f2[CLAUSE_WITH_ARITY_IDX](x, n);
}




static inline int Jlist3(int x, int y, int z) {
    return f3[LIST3_IDX](x, y, z);
}

static inline int Jerrorcomp(int x, int y, int z) {
    return f3[ERRORCOMP_IDX](x, y, z);
}


static inline int Jwlistcons(int x, int y, int th) {
    if (!Jwork_available(th, 1))
        return f3[WLISTCONS_IDX](x, y, th);
    return Jwork_cell(x, y, LIST, th);
}

static inline int Junify(int x, int y, int th) {
    return f3[UNIFY_IDX](x, y, th);
}

static inline int Junify_pair(int x, int y, int th) {
    return f3[UNIFY_PAIR_IDX](x, y, th);
}


static inline int Junify_var(int x, int y, int th) {
    return f3[UNIFY_VAR_IDX](x, y, th);
}

static inline int Junify_int(int x, int y, int th) {
    return f3[UNIFY_INT_IDX](x, y, th);
}

static inline int Junify_long(int x, int y, int th) {
    return f3[UNIFY_LONG_IDX](x, y, th);
}

static inline int Junify_big(int x, int y, int th) {
    return f3[UNIFY_BIG_IDX](x, y, th);
}

static inline int Junify_str(int x, int y, int th) {
    return f3[UNIFY_STR_IDX](x, y, th);
}

static inline int Junify_atom(int x, int y, int th) {
    return f3[UNIFY_ATOM_IDX](x, y, th);
}

static inline int Jprove_all(int x, int y, int th) {
    return f3[PROVE_ALL_IDX](x, y, th);
}


static inline int Jwcons(int x, int y, int th) {
    if (!Jwork_available(th, 1))
        return f3[WCONS_IDX](x, y, th);
    return Jwork_cell(x, y, 0, th);
}

static inline int Jwlist2(int x, int y, int th) {
    if (!Jwork_available(th, 2))
        return f3[WLIST2_IDX](x, y,th);
    int base = Jwp[th];
    Jwp[th] = base + 2;
    Jinit_work_cell(base, y, NIL, 0);
    return Jinit_work_cell(base + 1, x, base, 0);
}


static inline int Jplus(int x, int y, int th) {
    return f3[PLUS_IDX](x, y, th);
}

static inline int Jminus(int x, int y, int th) {
    return f3[MINUS_IDX](x, y, th);
}

static inline int Jmult(int x, int y, int th) {
    return f3[MULT_IDX](x, y, th);
}

static inline int Jdivide(int x, int y, int th) {
    return f3[DIVIDE_IDX](x, y, th);
}

static inline int Jmod(int x, int y, int th) {
    return f3[MOD_IDX](x, y, th);
}

static inline int Jexpt(int x, int y, int th) {
    return f3[EXPT_IDX](x, y, th);
}

static inline int Jleftshift(int x, int y, int th) {
    return f3[LEFTSHIFT_IDX](x, y, th);
}

static inline int Jrightshift(int x, int y, int th) {
    return f3[RIGHTSHIFT_IDX](x, y, th);
}

static inline int Jlogicaland(int x, int y, int th) {
    return f3[LOGICALAND_IDX](x, y, th);
}

static inline int Jlogicalor(int x, int y, int th) {
    return f3[LOGICALOR_IDX](x, y, th);
}


static inline int Jxor(int x, int y, int th) {
    return f3[XOR_IDX](x, y, th);
}


static inline int Jround(int x, int y, int th) {
    return f3[ROUND_IDX](x, y, th);
}

static inline int Jdiv(int x, int y, int th) {
    return f3[DIV_IDX](x, y, th);
}

static inline int Jcall_det(int x, int y, int th) {
    return f3[CALL_DET_IDX](x, y, th);
}



static inline int Jmakeconst(char* x) {
    return f4[MAKECONST_IDX](x);
}

static inline int Jmakepred(char* x) {
    return f4[MAKEPRED_IDX](x);
}

static inline int Jmakevar(char* x) {
    return f4[MAKEVAR_IDX](x);
}

static inline int Jmakeanony(char* x) {
    return f4[MAKEANONY_IDX](x);
}


static inline int Jmakestrflt(char* x) {
    return f4[MAKESTRFLT_IDX](x);
}

static inline int Jmakecomp(char* x) {
    return f4[MAKECOMP_IDX](x);
}

static inline int Jmakesys(char* x) {
    return f4[MAKESYS_IDX](x);
}

static inline int Jmakeope(char* x) {
    return f4[MAKEOPE_IDX](x);
}

static inline int Jmakeuser(char* x) {
    return f4[MAKEUSER_IDX](x);
}

static inline int Jmakestrlong(char* x) {
    return f4[MAKESTRLONG_IDX](x);
}

static inline int Jmakebig(char* x) {
    return f4[MAKEBIGX_IDX](x);
}

static inline int Jmakestr(char* x) {
    return f4[MAKESTR_IDX](x);
}

static inline int Jmakefun(char* x) {
    return f4[MAKEFUNC_IDX](x);
}



static inline int Jcallsubr(int x, int y, int z, int th) {
    return f5[CALLSUBR_IDX](x, y, z, th);
}

static inline int Jwlist3(int x, int y, int z, int th) {
    if (!Jwork_available(th, 3))
        return f5[WLIST3_IDX](x, y, z, th);
    int base = Jwp[th];
    Jwp[th] = base + 3;
    Jinit_work_cell(base, z, NIL, 0);
    Jinit_work_cell(base + 1, y, base, 0);
    return Jinit_work_cell(base + 2, x, base + 1, 0);
}



static inline char *Jgetname(int x)
{
    if (Jheap) return Jheap[x].name;
    return f6[GETNAME_IDX] (x);
}

static inline double Jget_flt(int x)
{
    if (Jheap) return Jheap[x].val.fltnum;
    return f7[GET_FLT_IDX](x);
}


//-------------SCBM--------------------------

enum {
    DATA_SIZE = 64, 
    SP_SCBM, CHOICE_SCBM, WP_SCBM, AC_SCBM,
    ARGLIST_SCBM, LABEL_SCBM, PROP_SCBM, FIRST_SCBM,
    LP_SCBM, OP_SCBM, PROTECT_SCBM, RETRY_LP_SCBM, RETRY_OP_SCBM,
    SCBM_ELT_SIZE,
};



// for bidirectional list 
typedef struct bidirectional {
    int back;
    int original_back;
    int front;
    int entity;
} bidirectional;

#ifndef LISTSIZE
#define LISTSIZE 200000
#endif
#ifndef OBJSIZE
#define OBJSIZE 200000
#endif
#define BUILTIN 0
#define NONDET  1
#define DET 2
#define TAIL 3
#define DYN 4
#define PROTECT 11

static bidirectional blist[LISTSIZE][THREADSIZE];
static int proof_obj[OBJSIZE][SCBM_ELT_SIZE][THREADSIZE];
static void* proof_goto[OBJSIZE][THREADSIZE];
int lp[THREADSIZE];  //list pointer
int op[THREADSIZE];  //object pointer
int pc[THREADSIZE];  //proof pointer 
int proof[THREADSIZE]; // proof counter
int call_flag[THREADSIZE];

static inline int Sconc(int x, int y, int th)
{
    if(x == NIL && y == NIL)
        return(NIL);
    else if(x==NIL)
        blist[y][th].front = x;
    else if(y==NIL)
        blist[x][th].back = y;
    else{
        blist[x][th].back = y;
        blist[y][th].front = x;
    }
    return(y);
}

static inline int Scons(int x,int y,int th)
{
    int addr;
    if (lp[th] >= LISTSIZE - 1)
	Jerrorcomp(RESOURCE_ERR, Jmakestr("overflow SCBM list size"), NIL);

    lp[th]++;
    addr = lp[th];
    blist[addr][th].entity = x;
    blist[addr][th].original_back = blist[addr][th].back = y;
    blist[addr][th].front = NIL;
    if(y != NIL)
        blist[y][th].front = addr;

    return(addr);
}

static inline int Sback(int x, int th)
{
    return(blist[x][th].back);
}


static inline int Sfront(int x, int th)
{
    return(blist[x][th].front);
}


static inline int Sentity(int x, int th)
{
    return(blist[x][th].entity);
}



static inline int Sfirst(int x, int th)
{   
    if(proof_obj[Sentity(x,th)][FIRST_SCBM][th] != NIL)
        return(1);
    else 
        return(0);
}

static inline int Sprotect(int x, int th)
{   
    if(proof_obj[Sentity(x,th)][PROTECT_SCBM][th] == PROTECT)
        return(1);
    else 
        return(0);
}


static inline int Sget_first(int x, int th)
{
    return(proof_obj[Sentity(x,th)][FIRST_SCBM][th]);
}

static inline void Sset_protect(int x, int th)
{
    proof_obj[x][PROTECT_SCBM][th] = PROTECT;
}



static inline int Snondet(int x, int th)
{
    if(proof_obj[Sentity(x,th)][PROP_SCBM][th] == NONDET)
        return(1);
    else 
        return(0);
}

// for call/1
static inline int Sreplace(int x,int y,int th)
{
    int addr,front,back;

    if (lp[th] >= LISTSIZE - 1)
	Jerrorcomp(RESOURCE_ERR, Jmakestr("overflow SCBM list size"), NIL);

    lp[th]++;
    addr = lp[th];
    front = Sfront(x,th);
    back = Sback(x,th);

    blist[addr][th].entity = y;
    blist[addr][th].front = front;
    if (front != NIL)
        blist[front][th].back = addr;
    blist[addr][th].original_back = blist[addr][th].back = back;
    if (back != NIL)
        blist[back][th].front = addr;
    return(addr);
}

// A literal cut cannot retry. Its unused retry slots hold the bounds
// after the complete clause body (including the continuation) was built.
static inline void Ssave_cut(int e, int th)
{
    proof_obj[e][RETRY_LP_SCBM][th] = lp[th];
    proof_obj[e][RETRY_OP_SCBM][th] = op[th];
}

// for cut operator
static inline int Scut(int x, int th)
{
    int e = Sentity(x,th);
    int owner = proof_obj[e][LABEL_SCBM][th];
    // Retain the enclosing retry link, dropping only choices inside this call.
    proof_obj[e][FIRST_SCBM][th] = Sget_first(owner,th);
    proof_obj[e][PROP_SCBM][th] = DET;
    Sconc(Sfront(owner,th),x,th);
    return Sback(x,th);
}

// Only direct clause cuts have a saved allocation boundary.
// Bindings and work cells can still be referenced by the continuation.
static inline void Scut_body(int x, int th)
{
    int e = Sentity(x,th);
    Scut(x,th);
    lp[th] = proof_obj[e][RETRY_LP_SCBM][th];
    op[th] = proof_obj[e][RETRY_OP_SCBM][th];
}

//for force backtrack when success
static inline int Sbacktrack1(int x, int th)
{
    int front,first;

    while(x != NIL){
        
        if(Snondet(x,th))
            return(x);

        if(Sfirst(x,th)){
            if(!Sprotect(x,th)){
                lp[th] = proof_obj[Sentity(x,th)][LP_SCBM][th];
                op[th] = proof_obj[Sentity(x,th)][OP_SCBM][th];
            }
            front = Sfront(x,th);
            first = Sget_first(x,th);
            Sconc(front,first,th);
            return(first);
        }
 
        x = Sfront(x,th);
    }

    return(x);
}


//for allfail
static inline int Sbacktrack2(int x, int th)
{
    int front,first;
    
   if(Sfirst(x,th)){
        if(!Sprotect(x,th)){
            lp[th] = proof_obj[Sentity(x,th)][LP_SCBM][th];
            op[th] = proof_obj[Sentity(x,th)][OP_SCBM][th];
        }
        front = Sfront(x,th);
        first = Sget_first(x,th);
        Sconc(front,first,th);
        return(first);
    } else {
        x = Sfront(x,th);
        while(x != NIL){
            
            if(Snondet(x,th))
                return(x);
            if(Sfirst(x,th)){
                if(!Sprotect(x,th)){
                    lp[th] = proof_obj[Sentity(x,th)][LP_SCBM][th];
                    op[th] = proof_obj[Sentity(x,th)][OP_SCBM][th];
                }
                front = Sfront(x,th);
                first = Sget_first(x,th);
                Sconc(front,first,th);
                return(first);
            }
             
            x = Sfront(x,th);
        }
    return(x);
    }
}


static inline int Smake_nondet(void* x, int n, int th)
{
    if (op[th] >= OBJSIZE - 1)
	Jerrorcomp(RESOURCE_ERR, Jmakestr("overflow SCBM object size"), NIL);

    op[th]++;
    proof_goto[op[th]][th] = x;
    proof_obj[op[th]][CHOICE_SCBM][th] = 0;
    proof_obj[op[th]][PROP_SCBM][th] = NONDET;
    proof_obj[op[th]][PROTECT_SCBM][th] = NIL;

    if(call_flag[th]){
        proof_obj[op[th]][FIRST_SCBM][th] = 
            proof_obj[blist[pc[th]][th].entity][FIRST_SCBM][th];
        proof_obj[op[th]][LP_SCBM][th] = lp[th] + n;
    } else if(n == -1){
        proof_obj[op[th]][FIRST_SCBM][th] = NIL;
    } else if(n == 0){
        proof_obj[op[th]][FIRST_SCBM][th] = pc[th];
        proof_obj[op[th]][LP_SCBM][th] = lp[th] + n;
    } else {
        proof_obj[op[th]][FIRST_SCBM][th] = NIL;
    }

    proof_obj[op[th]][OP_SCBM][th] = op[th];

    return(op[th]);
}


static inline int Smake_det(void* x, int n, int th)
{
    if (op[th] >= OBJSIZE - 1)
	Jerrorcomp(RESOURCE_ERR, Jmakestr("overflow SCBM object size"), NIL);

    op[th]++;
    proof_goto[op[th]][th] = x;
    proof_obj[op[th]][PROP_SCBM][th] = DET;
    proof_obj[op[th]][PROTECT_SCBM][th] = NIL;

    if(n == 0)
        proof_obj[op[th]][FIRST_SCBM][th] = pc[th];
    else 
        proof_obj[op[th]][FIRST_SCBM][th] = NIL;
    
    proof_obj[op[th]][LP_SCBM][th] = lp[th] + n;
    proof_obj[op[th]][OP_SCBM][th] = op[th];

    
    return(op[th]);
}




// A failed head has not changed the proof sequence.
static inline void Srelease_head(int th)
{
    int e = Sentity(pc[th],th);
    Junbind(proof_obj[e][SP_SCBM][th], th);
    Jset_ac(proof_obj[e][AC_SCBM][th], th);
    Jset_wp(proof_obj[e][WP_SCBM][th], th);
}

static inline void Srelease(int th)
{
    // A cut can splice out later goals. Restore them on clause retry.
    int x = pc[th];
    int e = Sentity(x,th);
    if (proof_obj[e][CHOICE_SCBM][th] != 0) {
        lp[th] = proof_obj[e][RETRY_LP_SCBM][th];
        op[th] = proof_obj[e][RETRY_OP_SCBM][th];
        while (x != NIL) {
            int next = blist[x][th].original_back;
            Sconc(x,next,th);
            if (next != NIL && Snondet(next,th))
                proof_obj[Sentity(next,th)][CHOICE_SCBM][th] = 0;
            x = next;
        }
    }
    Srelease_head(th);
}


static inline int Sget_choice(int th)
{
	return(proof_obj[blist[pc[th]][th].entity][CHOICE_SCBM][th]);
}

/* Match first_key/3 in compiler.pl. A negative key requests normal dispatch. */
static inline int Jfirst_key(int x, int th)
{
    if (!Jheap || !Jcell_size) return -1;
    while (Jvariant && x > Jcell_size && x < Jvariant_max) {
        x = Jvariant[x - Jcell_size][th];
        if (x == UNBIND) return -1;
    }
    if (x == NIL || !Jstructurep(x) || Jlistp(x)) return -1;
    int f = Jcar(x);
    if (f == NIL || !Jatomp(f)) return -1;
    const unsigned char *s = (const unsigned char *)Jgetname(f);
    if (!s) return -1;
    int key = 0;
    while (*s) key = (key * 33 + *s++) % 65521;
    return key;
}

/* The selected head's Sinc_choice advances past the indexed clauses. */
static inline void Sonly_choice(int count, int th)
{
    proof_obj[Sentity(pc[th],th)][CHOICE_SCBM][th] = count - 1;
}


static inline void Sinc_choice(int th)
{
    proof_obj[blist[pc[th]][th].entity][CHOICE_SCBM][th]++;
}


static inline void Sreset_choice(int th)
{
    proof_obj[blist[pc[th]][th].entity][CHOICE_SCBM][th] = 0;
}


static inline void Ssave_arg(int x, int th)
{
    proof_obj[op[th]][ARGLIST_SCBM][th] = x;
}


static inline int Sget_arg(int th)
{
	return(proof_obj[blist[pc[th]][th].entity][ARGLIST_SCBM][th]);
}

static inline void Sset_state(int th)
{
    int e = Sentity(pc[th],th);
    proof_obj[e][RETRY_LP_SCBM][th] = lp[th];
    proof_obj[e][RETRY_OP_SCBM][th] = op[th];
    proof_obj[blist[pc[th]][th].entity][SP_SCBM][th] = Jget_sp(th);
    proof_obj[blist[pc[th]][th].entity][AC_SCBM][th] = Jget_ac(th);
    proof_obj[blist[pc[th]][th].entity][WP_SCBM][th] = Jget_wp(th);
}


static fn3 predicate_answers_fn;

void init_predicate_answers(fn3 fn) {
    predicate_answers_fn = fn;
}

/* The choice is the current answer cell. Zero starts a fresh enumeration.
 * Srelease restores bindings before a retry and resets later choices. */
static inline int Senumerate(int goal, int th)
{
    int answers = Sget_choice(th);
    int target = Jcar(Jget_arg(goal));
    if (answers == NIL) {
        if (!predicate_answers_fn) {
            Jerrorcomp(RESOURCE_ERR, Jmakestr("SCBM runtime lacks predicate enumeration"), NIL);
            return 0;
        }
        answers = predicate_answers_fn(Jget_pred(goal), target, th);
        Sset_state(th); /* Keep the answer cells below the retry work pointer. */
    } else {
        answers = Jcdr(answers);
    }
    while (answers != NIL) {
        if (Junify(target, Jcar(answers), th) == YES) {
            proof_obj[Sentity(pc[th],th)][CHOICE_SCBM][th] = answers;
            return 1;
        }
        Srelease_head(th);
        answers = Jcdr(answers);
    }
    return 0;
}

static inline int Sinc_proof(int th)
{
    proof[th]++;
    return(YES);
}




static void Sdump(int th)
{
    int pt,entity;

    printf("pc = %d\n", pc[th]);

    pt = pc[th];
    /* 証明列の先頭を探す */
    while(Sfront(pt,th) != NIL)
        pt = Sfront(pt,th);

    while(pt != NIL){
        entity = blist[pt][th].entity;
        printf("label = %p \n", proof_goto[entity]);
        printf("choice = %d \n", proof_obj[entity][CHOICE_SCBM][th]);
        if(proof_obj[entity][PROP_SCBM][th] == NONDET)
            printf("prop = nondet\n");
        else 
            printf("prop = det\n");
        printf("sp = %d \n", proof_obj[entity][SP_SCBM][th]);
        printf("ac = %d \n", proof_obj[entity][AC_SCBM][th]);
        printf("wp = %d \n", proof_obj[entity][WP_SCBM][th]);
        printf("first = %d \n", proof_obj[entity][FIRST_SCBM][th]);
        printf("arglist = ");
        Jprint(Jderef(proof_obj[entity][ARGLIST_SCBM][th],th));printf("\n");
        printf("pt = %d entity = %d\n", pt, entity);
        printf("back = %d front = %d\n",Sback(pt,th), Sfront(pt,th));
        printf("current = %s\n", pt == pc[th] ? "YES" : "NO");
        printf("-----------------\n");

        pt = Sback(pt,th);
    }
}

static inline void Sdump_chain(int x, int th)
{
    int p;

    // Move to the head.
    p = x;
    while(Sfront(p,th) != NIL)
        p = Sfront(p,th);

    printf("forward: ");
    while(p != NIL){
        printf("%d ", Sentity(p,th));
        p = Sback(p,th);
    }
    printf("\n");

    // Move to the end.
    p = x;
    while(Sback(p,th) != NIL)
        p = Sback(p,th);

    printf("reverse: ");
    while(p != NIL){
        printf("%d ", Sentity(p,th));
        p = Sfront(p,th);
    }
    printf("\n");
}

//-----------Quick-Prolog---------------------

#include <stdint.h>
#include <string.h>

typedef struct {
    uint32_t info;
    int32_t entity;
} CELL;

_Static_assert(sizeof(CELL) == 8, "Quick-Prolog cell size");
#define Qtag(x) ((x).info & 0xffu)
#define Qarity(x) (((x).info >> 8) & 0xffu)
enum { Q_INT, Q_ATM, Q_VAR, Q_ANON, Q_LIS, Q_FUN, Q_IDX, Q_REF };

/* Each thread allocates above its active proofs. Qstart checks the
   compiler's bounds for the entire path before any clause is run. */
enum { Q_CAPACITY = 32, Q_GOALS = 512, Q_WORDS = 1024,
       Q_VARSIZE = 4 * (Q_CAPACITY + 4 * Q_GOALS) };
#ifndef Q_WORKSIZE
#define Q_WORKSIZE (4 * (Q_WORDS + 6 * Q_GOALS))
#endif
static CELL work_area[THREADSIZE][Q_WORKSIZE];
static CELL var_area[THREADSIZE][Q_VARSIZE];
static int local_stack[THREADSIZE][Q_VARSIZE];
static int Qwp[THREADSIZE], Qac[THREADSIZE], Qsp[THREADSIZE];

typedef struct { int wp, ac, sp; } QMark;

/* A nonlocal exit can skip the generated epilogue. Discard abandoned
   slots on the first entry of the next query, independently per thread. */
static const unsigned *Qquery;
static unsigned Qseen[THREADSIZE];

void init_query_counter(const unsigned *counter)
{
    Qquery = counter;
}

static inline QMark Qsave(int th)
{
    return (QMark){Qwp[th], Qac[th], Qsp[th]};
}

static inline QMark Qenter(int th)
{
    if (Qquery && Qseen[th] != *Qquery) {
        Qwp[th] = Qac[th] = Qsp[th] = 0;
        Qseen[th] = *Qquery;
    }
    return Qsave(th);
}

static inline CELL Qfresh(int th)
{
    int i = Qac[th]++;
    return var_area[th][i] = (CELL){Q_VAR, i};
}

static inline CELL Qcons_cell(CELL h, CELL t, int th)
{
    int i = Qwp[th];
    work_area[th][Qwp[th]++] = h;
    work_area[th][Qwp[th]++] = t;
    return (CELL){Q_LIS, i};
}

static inline CELL Qderef(CELL x, int th)
{
    while (Qtag(x) == Q_VAR) {
        CELL next = var_area[th][x.entity];
        if (Qtag(next) == Q_VAR && next.entity == x.entity)
            break;
        x = next;
    }
    return x;
}

/* Bind a dereferenced, unbound local variable. */
static inline int Qbind_local(CELL x, CELL value, int th)
{
    local_stack[th][Qsp[th]++] = x.entity;
    var_area[th][x.entity] = value;
    return YES;
}

static inline void Qunbind(int saved_sp, int th)
{
    while (Qsp[th] > saved_sp) {
        int i = local_stack[th][--Qsp[th]];
        var_area[th][i] = (CELL){Q_VAR, i};
    }
}

/* A separate proof imports its own variables. No outer slot can be
   on its trail, and Qfresh initializes every slot before reuse. */
static inline void Qleave(QMark base, int th)
{
    Qsp[th] = base.sp;
    Qac[th] = base.ac;
    Qwp[th] = base.wp;
}

/* Retrying a goal can undo bindings to variables in earlier goals. */
static inline void Qrestore(QMark saved, int th)
{
    Qunbind(saved.sp, th);
    Qleave(saved, th);
}

/* Convert a scalar cell to a runtime term. */
static inline int Qto_term(CELL x)
{
    return Qtag(x) == Q_INT ? Jmakeint(x.entity) : x.entity;
}

static inline int Qscalar(int v, CELL *x)
{
    if (v < 0 || v >= INT_FLAG)
        *x = (CELL){Q_INT, Jget_int(v)};
    else if (Jatomp(v))
        *x = (CELL){Q_ATM, v};
    else
        return 0;
    return 1;
}

static inline int Qfrom_term(int term, CELL *x, int th)
{
    return Qscalar(Jderef_tail(term, th), x);
}

/* CELL unification. The caller owns the trail checkpoint. */
static int Qunify_gen(CELL x, CELL y, int th);
static inline int Qunify_slot(CELL x, CELL y, int th);

/* The same atom name can have different symbol cells (see eqlp). */
static inline int Qsame_atom(int x, int y)
{
    return x == y || strcmp(Jgetname(x), Jgetname(y)) == 0 ? YES : NO;
}

static inline int Qsame_functor(int x, int y, int th)
{
    if (x == y)
        return YES;
    if (Jatomp(x) && Jatomp(y))
        return Qsame_atom(x, y);
    return Junify(x, y, th);
}

static inline int Qunify_int(CELL x, int32_t value, int th)
{
    if (Qtag(x) == Q_INT)
        return x.entity == value ? YES : NO;
    x = Qderef(x, th);
    if (Qtag(x) == Q_VAR)
        return Qbind_local(x, (CELL){Q_INT, value}, th);
    if (Qtag(x) == Q_ANON)
        return YES;
    if (Qtag(x) == Q_REF)
        return Junify(x.entity, Jmakeint(value), th);
    return Qtag(x) == Q_INT && x.entity == value ? YES : NO;
}

static inline int Qunify_atom(CELL x, int atom, int th)
{
    if (Qtag(x) == Q_ATM && x.entity == atom)
        return YES;
    x = Qderef(x, th);
    if (Qtag(x) == Q_VAR)
        return Qbind_local(x, (CELL){Q_ATM, atom}, th);
    if (Qtag(x) == Q_ANON)
        return YES;
    if (Qtag(x) == Q_REF)
        return Junify(x.entity, atom, th);
    if (Qtag(x) != Q_ATM)
        return NO;
    return Qsame_atom(x.entity, atom);
}

static inline int Qunify_nil(CELL x, int th)
{
    x = Qderef(x, th);
    if (Qtag(x) == Q_VAR)
        return Qbind_local(x, (CELL){Q_ATM, NIL}, th);
    if (Qtag(x) == Q_ANON)
        return YES;
    if (Qtag(x) == Q_REF)
        return Junify(x.entity, NIL, th);
    return Qtag(x) == Q_ATM && x.entity == NIL ? YES : NO;
}

/* Keep the same binding direction as Qunify_gen for two fresh variables. */
static inline int Qunify_var(CELL x, CELL y, int th)
{
    y = Qderef(y, th);
    if (Qtag(y) == Q_ANON)
        return YES;
    if (Qtag(y) != Q_VAR)
        return Qunify_gen(x, y, th);
    x = Qderef(x, th);
    if (Qtag(x) == Q_ANON || (Qtag(x) == Q_VAR && x.entity == y.entity))
        return YES;
    return Qbind_local(y, x, th);
}

/* The right operand is a pair. Iterate even through bound open tails. */
static inline int Qunify_pair(CELL x, CELL y, int th)
{
    if (Qtag(y) != Q_LIS)
        return NO;
    for (;;) {
        x = Qderef(x, th);
        if (Qtag(x) == Q_VAR)
            return Qbind_local(x, y, th);
        if (Qtag(x) != Q_LIS)
            return Qtag(x) == Q_ANON ? YES : NO;
        if (x.entity == y.entity)
            return YES;

        const CELL *a = work_area[th] + x.entity;
        const CELL *b = work_area[th] + y.entity;
        if (Qunify_slot(a[0], b[0], th) != YES)
            return NO;
        x = a[1];
        y = Qderef(b[1], th);
        if (Qtag(y) != Q_LIS)
            return Qunify_slot(x, y, th);
    }
}

/* Both offsets refer to the same work_area[th]. */
static inline int Qunify_fun(CELL x, CELL y, int th)
{
    if (Qtag(y) != Q_IDX)
        return NO;
    x = Qderef(x, th);
    if (Qtag(x) == Q_ANON)
        return YES;
    if (Qtag(x) == Q_VAR)
        return Qbind_local(x, y, th);
    if (Qtag(x) != Q_IDX)
        return NO;
    if (x.entity == y.entity)
        return YES;

    const CELL *a = work_area[th] + x.entity;
    const CELL *b = work_area[th] + y.entity;
    int n = Qarity(a[0]);
    if (Qtag(a[0]) != Q_FUN || Qtag(b[0]) != Q_FUN ||
        n != (int)Qarity(b[0]) || Qsame_functor(a[0].entity, b[0].entity, th) != YES)
        return NO;
    for (int i = 1; i <= n; ++i)
        if (Qunify_slot(a[i], b[i], th) != YES)
            return NO;
    return YES;
}

static inline int Qunify_slot(CELL x, CELL y, int th)
{
    switch (Qtag(y)) {
    case Q_INT: return Qunify_int(x, y.entity, th);
    case Q_ATM: return Qunify_atom(x, y.entity, th);
    case Q_VAR: return Qunify_var(x, y, th);
    case Q_LIS: return Qunify_pair(x, y, th);
    case Q_IDX: return Qunify_fun(x, y, th);
    default:    return Qunify_gen(x, y, th);
    }
}

static int Qunify_gen(CELL x, CELL y, int th)
{
    x = Qderef(x, th);
    y = Qderef(y, th);
    if (Qtag(x) == Q_ANON || Qtag(y) == Q_ANON)
        return YES;
    if (Qtag(x) == Qtag(y) && x.entity == y.entity)
        return YES;
    if (Qtag(y) == Q_VAR)
        return Qbind_local(y, x, th);
    if (Qtag(x) == Q_VAR)
        return Qbind_local(x, y, th);
    /* Runtime leaves share the enclosing clause's SCBM trail. */
    if (Qtag(x) == Q_REF || Qtag(y) == Q_REF) {
        CELL other = Qtag(x) == Q_REF ? y : x;
        if (Qtag(other) != Q_REF && Qtag(other) != Q_ATM && Qtag(other) != Q_INT)
            return NO;
        return Junify(Qto_term(x), Qto_term(y), th);
    }
    if (Qtag(x) != Qtag(y))
        return NO;
    if (Qtag(x) == Q_ATM)
        return Qsame_atom(x.entity, y.entity);
    if (Qtag(x) == Q_IDX)
        return Qunify_fun(x, y, th);
    if (Qtag(x) == Q_LIS)
        return Qunify_pair(x, y, th);
    return NO;
}

/* Q_IDX and Q_LIS offsets share the pattern base. Q_REF leaves remain
   SCBM terms. Only materialize a subtree when a runtime binding needs it. */
static inline int Qbuild_compound(const CELL *area, int pos, int th);

static inline int Qbuild_pattern_value(const CELL *area, CELL x, int th)
{
    int first = NIL, last = NIL;
    while (Qtag(x) == Q_LIS) {
        const CELL *pair = area + x.entity;
        int head = Qbuild_pattern_value(area, pair[0], th);
        int node = Jwlistcons(head, NIL, th);
        if (last == NIL)
            first = node;
        else
            Jset_cdr(last, node);
        last = node;
        x = pair[1];
    }
    int value = Qtag(x) == Q_IDX ? Qbuild_compound(area, x.entity, th) : Qto_term(x);
    if (last == NIL)
        return value;
    Jset_cdr(last, value);
    return first;
}

static inline int Qbuild_compound(const CELL *area, int pos, int th)
{
    CELL fun = area[pos];
    int args = NIL;
    for (int i = Qarity(fun); i > 0; --i) {
        CELL arg = area[pos + i];
        int value = Qtag(arg) == Q_IDX
            ? Qbuild_compound(area, arg.entity, th)
            : Qtag(arg) == Q_LIS
                ? Qbuild_pattern_value(area, arg, th)
                : Qto_term(arg);
        args = Jwcons(value, args, th);
    }
    return Jwcons(fun.entity, args, th);
}

/* Mirror data.c:follow_binding. Leave subterms in place so that a failed
   functor match does not expand the entire input before trying the next clause. */
static inline int Qfollow_binding(int x, int th)
{
    if (!Jvariant || !Jheap)
        return Jderef_tail(x, th);
    for (;;) {
        int next;
        if (x > Jcell_size && x < Jvariant_max)
            next = Jvariant[x - Jcell_size][th];
        else if (Jincell(x) && Jheap[x].tag == SINGLE && Jheap[x].aux == VAR)
            next = Jcar(x);
        else
            return x;
        if (next == UNBIND)
            return x;
        x = next;
    }
}

/* atomic/1 follows bindings but never needs the contents of a compound. */
static inline int Qatomic(int pred, int args, int th)
{
    if (!Jheap || !Jvariant)
        return Jcallsubr(pred, Jderef(args, th), NIL, th);
    int x = Qfollow_binding(Jcar(args), th);
    Jinc_proof(th);
    if (x < 0 || x >= INT_FLAG || Jatomp(x))
        return YES;
    if (!Jincell(x))
        return NO;
    int tag = Jheap[x].tag;
    return tag == LONGN || tag == BIGX || tag == FLTN ? YES : NO;
}

/* The compiler matched a binary expression. Use the runtime arithmetic
   functions for integer promotion; leave nested expressions and errors to is/2. */
static inline int Qis_binary(int pred, int args, int th, int (*op)(int,int,int))
{
    int expr = Jcadr(args);
    int x = Qfollow_binding(Jcadr(expr), th);
    int y = Qfollow_binding(Jcaddr(expr), th);
    if ((x >= 0 && x < INT_FLAG) || (y >= 0 && y < INT_FLAG))
        return Jcallsubr(pred, Jderef(args, th), NIL, th);
    Jinc_proof(th);
    int result = op(x, y, th);
    return Junify(Jderef(Jcar(args), th), result, th);
}

/* Inspect only the outer compound. The generic call handles lists, term
   construction, invalid modes and their usual exceptions. */
static inline int Qread_functor(int pred, int args, int th)
{
    int term = Qfollow_binding(Jcar(args), th);
    if (!Jstructurep(term) || Jlistp(term) || !Jatomp(Jcar(term)))
        return Jcallsubr(pred, Jderef(args, th), NIL, th);
    int name = Jderef(Jcadr(args), th);
    int arity = Jderef(Jcaddr(args), th);
    Jinc_proof(th);
    if (Junify(Jcar(term), name, th) != YES)
        return NO;
    return Junify(Jmakeint(Jlength(Jcdr(term))), arity, th);
}

static inline int Qread_arg(int pred, int args, int th)
{
    int index = Qfollow_binding(Jcar(args), th);
    int term = Qfollow_binding(Jcadr(args), th);
    if (index < INT_FLAG || !Jstructurep(term) || Jlistp(term))
        return Jcallsubr(pred, Jderef(args, th), NIL, th);
    Jinc_proof(th);
    int i = Jget_int(index);
    for (int p = Jcdr(term); p != NIL && Jstructurep(p); p = Jcdr(p)) {
        if (i == 1) {
            int out = Jderef(Jcaddr(args), th);
            return Junify(out, Jderef(Jcar(p), th), th);
        }
        if (--i <= 0) break;
    }
    return NO;
}

/* Match prefix_keys in compiler.pl. -1 keeps sequential dispatch, 0 skips
   all compound heads. A key hit still requires full head unification. */
static inline int Qfirst_shape(int term, int th)
{
    if (!Jheap || !Jcell_size || !Jvariant)
        return -1;
    int v = Qfollow_binding(term, th);
    if (v == NIL || Jlistp(v))
        return 0;
    if (!Jstructurep(v)) {
        if (v > Jcell_size && v < Jvariant_max)
            return -1;
        if (Jincell(v) && Jheap[v].tag == SINGLE && !Jatomp(v))
            return -1;
        return 0;
    }
    int hash = Jfirst_key(v, th);
    if (hash < 0)
        return -1;
    int arity = 0;
    for (int args = Jcdr(v); args != NIL; args = Jcdr(args)) {
        if (!Jstructurep(args) || ++arity >= 256)
            return -1;
    }
    return hash * 256 + arity;
}

static inline int Qmatch_pattern_value(int term, const CELL *area, CELL x, int th);

/* Match in argument order. The enclosing clause owns the SCBM trail. */
static inline int Qmatch_compound(int term, const CELL *area, int pos, int th)
{
    int v = Qfollow_binding(term, th);
    if (!Jstructurep(v)) {
        /* Older loaders without term bounds delegate classification to Junify. */
        if (Jcell_size && !(v > Jcell_size && v < Jvariant_max)) {
            if (!Jincell(v) || Jheap[v].tag != SINGLE)
                return NO;
            if (Jheap[v].aux == ANONY)
                return YES;
            if (Jheap[v].aux != VAR)
                return NO;
        }
        return Junify(v, Qbuild_compound(area, pos, th), th);
    }
    CELL fun = area[pos];
    if (Jlistp(v) || Qsame_functor(Jcar(v), fun.entity, th) != YES)
        return NO;
    int args = Jcdr(v);
    for (int i = 1; i <= (int)Qarity(fun); ++i) {
        if (args == NIL)
            return NO;
        CELL arg = area[pos + i];
        int ok = Qtag(arg) == Q_IDX
            ? Qmatch_compound(Jcar(args), area, arg.entity, th)
            : Qtag(arg) == Q_LIS
                ? Qmatch_pattern_value(Jcar(args), area, arg, th)
                : Junify(Jcar(args), Qto_term(arg), th);
        if (ok != YES)
            return NO;
        args = Jcdr(args);
    }
    return args == NIL ? YES : NO;
}

/* Match X = [H|T] without copying an existing pair. Keep both fields
   as runtime terms so open tails and shared variables retain their identity.
   The generated clause owns the trail checkpoint if the tail fails. */
static inline int Qmatch_pair(int term, int head, int tail, int th)
{
    int v = Jderef_tail(term, th);
    if (v != NIL && Jlistp(v)) {
        if (Junify(Jcar(v), head, th) != YES)
            return NO;
        return Junify(Jcdr(v), tail, th);
    }
    return Junify(term, Jwlistcons(head, tail, th), th);
}

/* Iterate over the spine and recurse only into nested elements. */
static inline int Qmatch_pattern_value(int term, const CELL *area, CELL x, int th)
{
    while (Qtag(x) == Q_LIS) {
        int v = Qfollow_binding(term, th);
        if (v == NIL)
            return NO;
        if (!Jlistp(v)) {
            if (Jincell(v) && Jheap[v].tag == SINGLE && Jheap[v].aux == ANONY)
                return YES;
            if (Jcell_size && !Jvariablep(v))
                return NO;
            return Junify(v, Qbuild_pattern_value(area, x, th), th);
        }
        const CELL *pair = area + x.entity;
        if (Qmatch_pattern_value(Jcar(v), area, pair[0], th) != YES)
            return NO;
        term = Jcdr(v);
        x = pair[1];
    }
    if (Qtag(x) == Q_IDX)
        return Qmatch_compound(term, area, x.entity, th);
    if (Qtag(x) == Q_INT) {
        CELL input = term < 0 || term >= INT_FLAG
            ? (CELL){Q_INT, Jget_int(term)} : (CELL){Q_REF, term};
        return Qunify_int(input, x.entity, th);
    }
    if (Qtag(x) == Q_ATM) {
        CELL input = {Jatomp(term) ? Q_ATM : Q_REF, term};
        return Qunify_atom(input, x.entity, th);
    }
    return Junify(term, x.entity, th);
}

/* Exactly one array is present. The first count cells describe the list
   elements. Nested pairs and FUN blocks follow in the same array.
   The enclosing clause owns the SCBM trail, even on a later mismatch. */
static inline int Qmatch_literal_list(int term, const int32_t *ints,
                                      const CELL *cells, int count, int end, int th)
{
    int tail = term;
    for (int i = 0; i < count; ++i) {
        tail = Qfollow_binding(tail, th);
        if (tail == NIL)
            return NO;
        if (!Jlistp(tail)) {
            if (Jincell(tail) && Jheap[tail].tag == SINGLE && Jheap[tail].aux == ANONY)
                return YES;
            if (Jcell_size && !Jvariablep(tail))
                return NO;
            int suffix = end;
            for (int j = count - 1; j >= i; --j) {
                int value;
                if (ints)
                    value = Jmakeint(ints[j]);
                else
                    value = Qbuild_pattern_value(cells, cells[j], th);
                suffix = Jwlistcons(value, suffix, th);
            }
            return Junify(tail, suffix, th);
        }
        int head = Jcar(tail);
        CELL value = ints ? (CELL){Q_INT, ints[i]} : cells[i];
        if (Qmatch_pattern_value(head, cells, value, th) != YES)
            return NO;
        tail = Jcdr(tail);
    }
    return end == NIL ? Junify_nil(tail, th) : Junify(tail, end, th);
}

static inline int Qmatch_int_list(int term, const int32_t *values, int count, int th)
{
    return Qmatch_literal_list(term, values, NULL, count, NIL, th);
}

static inline int Qmatch_scalar_list(int term, const CELL *values, int count, int th)
{
    return Qmatch_literal_list(term, NULL, values, count, NIL, th);
}

static inline int Qmatch_open_list(int term, const CELL *values, int count, int end, int th)
{
    return Qmatch_literal_list(term, NULL, values, count, end, th);
}

/* Goals and runtime variable identities belong to one SCBM invocation. */
enum { Q_FALLBACK = -1, Q_JOIN, Q_REVERSE, Q_LINEAR };

/* Collect a closed scalar prefix before changing any runtime state.
   Build the result backwards so the suffix retains its original sharing. */
static inline int Qtail_join(int xs, int suffix, int out, int th)
{
    CELL prefix[Q_WORDS];
    int n = 0;
    out = Qfollow_binding(out, th);
    if (!Jvariablep(out))
        return Q_FALLBACK;
    while ((xs = Qfollow_binding(xs, th)) != NIL) {
        if (n == Q_WORDS || !Jlistp(xs) ||
            !Qscalar(Qfollow_binding(Jcar(xs), th), &prefix[n]))
            return Q_FALLBACK;
        ++n;
        xs = Jcdr(xs);
    }
    while (n) {
        suffix = Jwlistcons(Qto_term(prefix[--n]), suffix, th);
        Jinc_proof(th);
        Sinc_proof(th);
    }
    return Junify(out, suffix, th);
}

static inline int Qsmall_int(int term, CELL *value, int th)
{
    return Qscalar(Qfollow_binding(term, th), value) && Qtag(*value) == Q_INT;
}

/* Validate before binding outputs or counting any simulated calls. */
static inline int Qread_ints(int xs, CELL *a, int th)
{
    int n = 0;
    while ((xs = Qfollow_binding(xs, th)) != NIL) {
        if (n == Q_WORDS || !Jlistp(xs) || !Qsmall_int(Jcar(xs), a+n, th))
            return -1;
        ++n;
        xs = Jcdr(xs);
    }
    return n;
}

/* Preserve the order on both sides, including values equal to the pivot. */
static inline int Qsplit_ints(CELL *a, int n, CELL pivot, CELL *tmp, int th)
{
    int l = 0, r = n;
    for (int i = 0; i < n; ++i) {
        if (a[i].entity < pivot.entity)
            tmp[l++] = a[i];
        else
            tmp[--r] = a[i];
        Jinc_proof(th); Sinc_proof(th); /* comparison */
        Jinc_proof(th); Sinc_proof(th); /* tail call */
    }
    for (int i = 0; i < l; ++i)
        a[i] = tmp[i];
    for (int i = l; i < n; ++i)
        a[i] = tmp[n-1-i+l];
    return l;
}

static inline int Qprepend_ints(CELL *a, int n, int end, int th)
{
    while (n)
        end = Jwlistcons(Jmakeint(a[--n].entity), end, th);
    return end;
}

static inline int Qtail_partition(int xs, int y, int left, int right, int th)
{
    CELL a[Q_WORDS], tmp[Q_WORDS], pivot;
    left = Qfollow_binding(left, th);
    right = Qfollow_binding(right, th);
    if (left == right || !Jvariablep(left) || !Jvariablep(right) ||
        !Qsmall_int(y, &pivot, th))
        return Q_FALLBACK;
    int n = Qread_ints(xs, a, th);
    if (n < 0)
        return Q_FALLBACK;
    int l = Qsplit_ints(a, n, pivot, tmp, th);
    if (Junify(left, Qprepend_ints(a, l, NIL, th), th) != YES)
        return NO;
    return Junify(right, Qprepend_ints(a+l, n-l, NIL, th), th);
}

/* Recurse on the smaller side to bound C stack use even for sorted input. */
static void Qsort_ints(CELL *a, int n, CELL *tmp, int th)
{
    while (n) {
        CELL pivot = a[0];
        Jinc_proof(th); Sinc_proof(th); /* partition */
        int l = Qsplit_ints(a+1, n-1, pivot, tmp, th);
        for (int i = 0; i < l; ++i)
            a[i] = a[i+1];
        a[l] = pivot;
        int r = n-1-l;
        Jinc_proof(th); Sinc_proof(th); /* right */
        Jinc_proof(th); Sinc_proof(th); /* left */
        if (l < r) {
            Qsort_ints(a, l, tmp, th);
            a += l+1;
            n = r;
        } else {
            Qsort_ints(a+l+1, r, tmp, th);
            n = l;
        }
    }
}

static inline int Qtail_sort(int xs, int out, int end, int th)
{
    CELL a[Q_WORDS], tmp[Q_WORDS];
    out = Qfollow_binding(out, th);
    if (!Jvariablep(out) || out == Qfollow_binding(end, th))
        return Q_FALLBACK;
    int n = Qread_ints(xs, a, th);
    if (n < 0)
        return Q_FALLBACK;
    Qsort_ints(a, n, tmp, th);
    return Junify(out, Qprepend_ints(a, n, end, th), th);
}

typedef struct QGoal QGoal;
typedef int (*QRule)(QGoal *, QGoal *, int, int);
struct QGoal {
    CELL arg[3];
    QRule rule;
    QMark saved;
};

typedef struct {
    QMark base;
    int external[Q_CAPACITY], inputs;
    QGoal root, *goals;
    unsigned char endpoint[Q_CAPACITY];
    int shared, nested, closed, internal;
} QProof;

/* Bound the nesting and the total number of pairs, including cyclic input.
   Track variables in whole arguments and list tails. Sharing them with
   elements could form a rational tree, which needs runtime unification. */
static inline int Qread_cell(QProof *p, int term, CELL *out, int depth,
                             int th)
{
    int endpoint = depth == 0;
    int v = Qfollow_binding(term, th);
    while (v != NIL && Jlistp(v)) {
        if (depth >= 32 || Qwp[th] - p->base.wp >= Q_WORDS || Qwp[th] > Q_WORKSIZE - 2)
            return 0;
        if (depth)
            p->nested = 1;
        endpoint = 1;
        *out = (CELL){Q_LIS, Qwp[th]};
        CELL *pair = work_area[th] + Qwp[th];
        Qwp[th] += 2;
        if (!Qread_cell(p, Jcar(v), pair, depth + 1, th))
            return 0;
        out = pair + 1;
        v = Qfollow_binding(Jcdr(v), th);
    }
    if (Qscalar(v, out))
        return 1;
    int anon = Jincell(v) && Jheap[v].tag == SINGLE && Jheap[v].aux == ANONY;
    if (!anon) {
        if (!Jvariablep(v))
            return 0;
        for (int i = 0; i < p->inputs; ++i) {
            if (p->external[i] != v)
                continue;
            if (endpoint || p->endpoint[i])
                return 0;
            p->shared = 1;
            *out = (CELL){Q_VAR, p->base.ac + i};
            return 1;
        }
    }
    if (p->inputs == Q_CAPACITY || Qac[th] == Q_VARSIZE)
        return 0;
    p->external[p->inputs] = anon ? UNBIND : v;
    p->endpoint[p->inputs++] = endpoint;
    *out = Qfresh(th);
    return 1;
}

static inline int Qclosed_length(CELL x, int th)
{
    int n = 0;
    while (Qtag(x) == Q_LIS) {
        ++n;
        x = work_area[th][x.entity + 1];
    }
    return Qtag(x) == Q_VAR ? -1 : n;
}

/* Reserve the entire search path before the first answer. Never switch
   representations halfway through enumeration or replay a continuation. */
static inline int Qstart(QProof *p, int mode, QRule rule, int arity, int args, int th)
{
    p->base = Qenter(th);
    p->inputs = 0;
    p->nested = p->shared = 0;
    QGoal *g = &p->root;
    *g = (QGoal){.rule = rule};
    for (int i = 0; i < arity; ++i) {
        if (!Qread_cell(p, Jcar(args), &g->arg[i], 0, th))
            return 0;
        args = Jcdr(args);
    }
    if (p->shared && (p->nested || mode == Q_LINEAR))
        return 0;
    int n = Qclosed_length(g->arg[0], th);
    p->closed = n >= 0;
    if (mode == Q_JOIN) {
        int m = Qclosed_length(g->arg[2], th);
        if (n < 0 || (m >= 0 && m < n))
            n = m;
    } else if (mode == Q_REVERSE && n >= 0) {
        /* Two body goals per reverse step and 0+...+(n-1) join steps. */
        n = 2 * n + n * (n - 1) / 2;
    }
    int count = n + 1;
    if (n < 0 || count > Q_GOALS || Qac[th] + 4 * count > Q_VARSIZE ||
        Qwp[th] + 6 * count > Q_WORKSIZE)
        return 0;
    return count;
}

/* The goal index is relative to the invocation's saved SCBM object pointer.
   Body goals are allocated together, before the first one runs. */
static inline int Qstep(QProof *p, int index, int saved_op, int th)
{
    QGoal *g = p->goals + index;
    if (Sget_choice(th) == 0) {
        Sset_state(th);
        g->saved = Qsave(th);
    } else {
        Srelease(th);
        Qrestore(g->saved, th);
    }
    while (Sget_choice(th) < 2) {
        int clause = Sget_choice(th);
        Sinc_choice(th);
        int count = g->rule(g, p->goals + (op[th] - saved_op), clause, th);
        if (count >= 0)
            return count;
        Qrestore(g->saved, th);
    }
    return -1;
}

/* Unbound internal variables must map to the same runtime variable on
   every occurrence. The mapping is local to a single answer. */
static inline int Qanswer_term(QProof *p, CELL x, int *map, int th)
{
    x = Qderef(x, th);
    if (Qtag(x) == Q_VAR) {
        int i = x.entity - p->base.ac;
        if (map[i] == UNBIND)
            map[i] = Jmakevariant(th);
        return map[i];
    }
    if (Qtag(x) != Q_LIS)
        return Qto_term(x);
    int h = Qanswer_term(p, work_area[th][x.entity], map, th);
    int t = Qanswer_term(p, work_area[th][x.entity + 1], map, th);
    return Jwlistcons(h, t, th);
}

static inline int Qpublish(QProof *p, int th)
{
    int map[Q_CAPACITY + 4 * Q_GOALS];
    for (int i = 0; i < Qac[th] - p->base.ac; ++i)
        map[i] = i < p->inputs ? p->external[i] : UNBIND;
    for (int i = 0; i < p->inputs; ++i) {
        if (p->external[i] == UNBIND)
            continue;
        int value = Qanswer_term(p, (CELL){Q_VAR, p->base.ac + i}, map, th);
        if (value != p->external[i] && Junify(p->external[i], value, th) != YES)
            return NO;
    }
    return YES;
}
