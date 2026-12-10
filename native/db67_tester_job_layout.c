/* Own type layout only. No GUI/process/native/IPC/input/speech calls. */
#define EU5ACCESS_DB67_STAGE_SELFTEST
#include "db67_stage_core.c"
int main(void){
    printf("{\"size\":%zu,\"window\":%zu,\"thread\":%zu,\"accepted\":%zu,\"finished\":%zu,\"generation\":%zu,\"serial\":%zu,\"state\":%zu,\"cancelled\":%zu,\"called\":%zu,\"returned\":%zu}\n",
        sizeof(S67TesterJob),offsetof(S67TesterJob,window),offsetof(S67TesterJob,thread),offsetof(S67TesterJob,accepted),offsetof(S67TesterJob,finished),
        offsetof(S67TesterJob,generation),offsetof(S67TesterJob,serial),offsetof(S67TesterJob,state),offsetof(S67TesterJob,cancelled),offsetof(S67TesterJob,called),offsetof(S67TesterJob,returned));
    return 0;
}
