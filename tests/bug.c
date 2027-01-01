#include "jump.h"
static int c_foo(int arglist, int rest, int th);
__attribute__((noinline,noclone))
static int user_scbm(int pred, int arity, int clause, int arglist, int rest, int th);
static int c_foo(int arglist, int rest, int th){
int arg1,varX,n,body,save1,save2,save3,goal,cont,clause,res;
Sinc_proof(th);
n = Jarity_count(arglist);
save1 = Jget_wp(th);
save2 = Jget_sp(th);
save3 = Jget_ac(th);
if(n == 1){
arg1 = Jcar(arglist);
CELL input;
if (Qfrom_term(arg1, &input, th)) {
QFrame q; Qinit(&q);
CELL head = {Q_VAR, q.ac++};
if (Qunify_var(input, head, &q, th) == YES) {
int value = Qto_term(Qderef(head, &q));
Qunbind(0, &q);
Sinc_proof(th);
if (Jcall_det(Jmakesys("write"), Jwcons(value,NIL,th), th) == YES)
return Jprove_all(rest,Jget_sp(th),th);
Jset_ac(save3,th); Junbind(save2,th); Jset_wp(save1,th);
} return NO; }
varX = Jmakevariant(th);
arg1 = Jcar(arglist);
if(Junify_var(arg1,varX,th) == YES)
if (Sinc_proof(th), Jcall_det(Jmakesys("write"),Jwcons(varX,NIL,th),th) == YES)

return(Jprove_all(rest,Jget_sp(th),th));
Jset_ac(save3,th);
Junbind(save2,th);
Jset_wp(save1,th);
return(NO);}
}
void init_tpredicate(void){
(deftpred)("foo",c_foo,1,2);
}
void init_declare(void){
int body,th; th=0;
}
static int user_scbm(int pred, int arity, int clause, int arglist, int rest, int th){
void *next;
int arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9,arg10,subr_number,front,back,i,callpred,callprop,dyn_pred;
int body[50][THREADSIZE], body1[50][THREADSIZE];
int proof_result, saved_pc = pc[th], saved_lp = lp[th], saved_op = op[th];
if(!call_flag[th]){pc[th] = NIL; if(saved_pc == NIL) proof[th] = 0;}
switch(pred){
}
loop:
if(pc[th] == NIL) goto success;
next = proof_goto[blist[pc[th]][th].entity][th];
clause = Sget_choice(th);
arglist = Sget_arg(th);
goto *next;
scbm_meta_call:
if(Sget_choice(th) == 0) Sset_state(th); else Srelease(th);
callpred = Jderef(arglist,th);
if(Jget_pred(callpred)==AND || Jget_pred(callpred)==OR){
int both = Jget_pred(callpred)==AND;
if(Sget_choice(th) >= (both ? 1 : 2)) goto allfail;
front = Sfront(pc[th],th); back = Sback(pc[th],th);
body[0][th] = Smake_nondet(&&scbm_meta_call,0,th);
proof_obj[op[th]][LABEL_SCBM][th] = proof_obj[Sentity(pc[th],th)][LABEL_SCBM][th];
Ssave_arg(Sget_choice(th) ? Jcaddr(callpred) : Jcadr(callpred),th);
Sinc_choice(th);
if(both){
body[1][th] = Smake_nondet(&&scbm_meta_call,1,th);
proof_obj[op[th]][LABEL_SCBM][th] = proof_obj[Sentity(pc[th],th)][LABEL_SCBM][th];
Ssave_arg(Jcaddr(callpred),th);
back = Scons(body[1][th],back,th);}
pc[th] = Scons(body[0][th],back,th);
Sconc(front,pc[th],th); goto loop;}
if(callpred==CUT){Scut(pc[th],th); goto success;}
callprop = Jget_prop(callpred);
switch(callprop){
case(NONDET):
call_flag[th] = 1;
pc[th] = Jcallsubr(Jget_pred(callpred),Jget_arg(callpred),NIL,th);
call_flag[th] = 0;
goto loop;
case(BUILTIN):
if(Jget_pred(callpred)==1686 && Jlength(Jget_arg(callpred))==1){
if(Senumerate(callpred,th)) goto success;
goto allfail;}
if(Jget_pred(callpred)==481 && Jlength(Jget_arg(callpred))==1){
if(Senumerate(callpred,th)) goto success;
goto allfail;}
case(DET):
case(TAIL):
if(Sget_choice(th) != 0) goto allfail;
Sinc_choice(th);
if(Jcallsubr(Jget_pred(callpred),Jget_arg(callpred),NIL,th)==YES) goto success;
goto allfail;
case(DYN):
arglist = Jget_arg(callpred);
dyn_pred = Jclause_with_arity(Jget_pred(callpred),Jlength(arglist));
for(i=Sget_choice(th); i>0 && dyn_pred!=NIL; --i) dyn_pred=Jcdr(dyn_pred);
while(dyn_pred != NIL){
Sinc_choice(th);
if(Junify(arglist,Jget_arg(Jcar(dyn_pred)),th) == YES) goto success;
Srelease(th);
dyn_pred = Jcdr(dyn_pred);
arglist = Jget_arg(Jderef(Sget_arg(th),th));
}
default: goto allfail;
}
success:
if(Sback(pc[th],th) == NIL){
if(Jprove_all(rest,Jget_sp(th),th) == YES) {Jset_proof(proof[th],th); proof_result = YES; goto finish_proof;}
pc[th] = Sbacktrack1(pc[th],th);
if (pc[th] == NIL) {proof_result = NO; goto finish_proof;}
else goto loop;}
else{pc[th]=Sback(pc[th],th);goto loop;}

allfail:
Sreset_choice(th);
pc[th] = Sbacktrack2(pc[th],th);
if(pc[th] == NIL) {Jset_proof(proof[th],th); proof_result = NO; goto finish_proof;}
else goto loop;
failse:
pc[th] = Sbacktrack2(pc[th],th);
if (pc[th] == NIL) {Jset_proof(proof[th],th); proof_result = NO; goto finish_proof;}
else goto loop;
finish_proof:
pc[th] = saved_pc; lp[th] = saved_lp; op[th] = saved_op;
return(proof_result);
}
