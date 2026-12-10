static BOOL s67t_input_ready(void) {
    RdsScope *scope=rds_begin();if(!scope)return FALSE;uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    Db67ModeTarget target={.image_base=base};Db67ModeInput expected={0};Db67InputReadiness result;
    Db67InputReadOps ops={NULL,s67p_read};unsigned char block=1;
    BOOL okay=read_exact(base+S67_TESTER_BLOCK_RVA,&block,1) && !block &&
        read_exact(base+DB67_MODE_INPUT_ROOT_RVA,&expected.root,8) && s67r_pointer(expected.root) &&
        read_exact(expected.root+0x178,&expected.backend,8) && s67r_pointer(expected.backend) &&
        read_exact(expected.backend,&expected.vtable,8);
    const unsigned slots[3]={0x20,0x30,0x28};
    for(unsigned i=0;okay && i<3;++i)okay=read_exact(expected.vtable+slots[i],&expected.method[i],8);
    okay=okay && db67_input_readiness_check(&ops,&target,&expected,&result)==DB67_INPUT_READY;
    return rds_finish(scope,okay);
}
static BOOL s67t_button_ready(const Menu *menu,const S67Tester *tester) {
    RdsScope *scope=rds_begin();if(!scope)return FALSE;uint32_t masks[2];unsigned char state=0;
    BOOL okay=s67t_input_context(menu,tester) && read_exact(tester->text.ok_button+0x8E0,masks,8) && !masks[0] && !masks[1] &&
        read_exact(tester->text.ok_button+0x8F0,&state,1) && state==1;
    return rds_finish(scope,okay);
}
