static void test_tree(void) {
    AchDocument tree={0}; WCHAR speech[MAX_TESTER_SPEECH];
    unsigned char title[0x500]={0},counter[0x500]={0};
    fixture_pdx(title+0x3C8,"Easy"); fixture_pdx(counter+0x3C8,"0 / 2");
    tree.loaded=TRUE; tree.layout.window=10; tree.model.address=11;
    tree.count=8; tree.rows=3;
    tree.model.group[0].model=100; tree.model.group[0].visible_count=2;
    tree.model.group[1].model=110; tree.model.group[1].visible_count=1;
    tree.model.group[0].title=(uintptr_t)title; tree.model.group[0].counter=(uintptr_t)counter;
    tree.items[0]=(AchItem){ACH_FILTER_ALL,0,0,0}; tree.items[1]=(AchItem){ACH_FILTER_UNLOCKED,0,0,0};
    tree.items[2]=(AchItem){ACH_GROUP,0,100,0}; tree.items[3]=(AchItem){ACH_ROW,0,200,0};
    tree.items[4]=(AchItem){ACH_ROW,0,210,1}; tree.items[5]=(AchItem){ACH_GROUP,1,110,0};
    tree.items[6]=(AchItem){ACH_ROW,1,220,0}; tree.items[7]=(AchItem){ACH_CLOSE,0,0,0};
    CHECK(ach_tree_build(&tree,0) && tree.view_count==5 && tree.expanded==0);
    CHECK(tree.view[2]==2 && tree.view[3]==5 && tree.view[4]==7);
    tree.selection=2;
    CHECK(ach_format_item(&tree,FALSE,speech) && wcsstr(speech,L"poziom 1, zwinięta"));
    CHECK(ach_tree_move(&tree,NAV_RIGHT) && tree.selection==2 && tree.expanded==1 && tree.view_count==7);
    CHECK(ach_format_item(&tree,FALSE,speech) && wcsstr(speech,L"poziom 1, rozwinięta"));
    CHECK(ach_tree_move(&tree,NAV_NEXT) && ach_selected_item(&tree)->model==200);
    CHECK(ach_tree_move(&tree,NAV_NEXT) && ach_selected_item(&tree)->model==210);
    CHECK(ach_tree_move(&tree,NAV_NEXT) && ach_selected_item(&tree)->kind==ACH_GROUP && ach_selected_item(&tree)->group==1);
    CHECK(ach_tree_move(&tree,NAV_PREVIOUS) && ach_selected_item(&tree)->model==210);
    CHECK(ach_tree_move(&tree,NAV_LEFT) && tree.selection==2 && tree.expanded==1);
    CHECK(ach_tree_move(&tree,NAV_LEFT) && tree.selection==2 && tree.view_count==5 && tree.expanded==0);
    CHECK(ach_tree_move(&tree,NAV_NEXT) && ach_selected_item(&tree)->group==1);
    CHECK(ach_tree_move(&tree,NAV_RIGHT) && tree.selection==3 && tree.expanded==2 && tree.view_count==6);
    CHECK(ach_tree_move(&tree,NAV_RIGHT) && ach_selected_item(&tree)->model==220);
    CHECK(ach_tree_move(&tree,NAV_RIGHT) && ach_selected_item(&tree)->model==220); /* leaf */
    CHECK(ach_tree_move(&tree,NAV_LEFT) && tree.selection==3);
    CHECK(ach_tree_move(&tree,NAV_LEFT) && tree.view_count==5 && tree.expanded==0);
    CHECK(ach_tree_move(&tree,NAV_LAST) && ach_selected_item(&tree)->kind==ACH_CLOSE);
    CHECK(ach_tree_move(&tree,NAV_NEXT) && ach_selected_item(&tree)->kind==ACH_CLOSE);
    CHECK(ach_tree_move(&tree,NAV_FIRST) && tree.selection==0);
    CHECK(ach_tree_move(&tree,NAV_PREVIOUS) && tree.selection==0);
    CHECK(ach_tree_move(&tree,NAV_LEFT) && tree.selection==0);
    CHECK(ach_tree_move(&tree,NAV_RIGHT) && tree.selection==0);
    CHECK(!ach_tree_move(&tree,NAV_ACTIVATE));
    CHECK(ach_tree_build(&tree,31) && tree.expanded==3 && tree.view_count==8);
    tree.selection=4; AchTreeState state; ach_tree_save(&tree,&state);
    CHECK(state.valid && state.selected.model==210);
    CHECK(ach_tree_build(&tree,0) && ach_tree_restore(&tree,&state) &&
          tree.expanded==3 && ach_selected_item(&tree)->model==210);
    tree.model.filter=2; tree.selection=0;
    CHECK(ach_tree_build(&tree,0) && ach_tree_restore(&tree,&state) && !tree.expanded && tree.selection==0);
    tree.model.filter=0; tree.model.group[0].model=101;
    CHECK(ach_tree_build(&tree,0) && ach_tree_restore(&tree,&state) && tree.expanded==2);
    tree.model.group[0].model=100;
    /* Removed selected leaf returns to its surviving parent, not another row. */
    tree.items[4]=tree.items[5]; tree.items[5]=tree.items[6]; tree.items[6]=tree.items[7];
    tree.count=7; tree.rows=2; tree.model.group[0].visible_count=1;
    CHECK(ach_tree_build(&tree,0) && ach_tree_restore(&tree,&state) && tree.selection==2 &&
          ach_selected_item(&tree)->kind==ACH_GROUP && ach_selected_item(&tree)->group==0);
    tree.items[5].group=0; CHECK(!ach_tree_build(&tree,3)); tree.items[5].group=1;
    tree.items[3].slot=1; CHECK(!ach_tree_build(&tree,3)); tree.items[3].slot=0;
    tree.items[4].group=0; CHECK(!ach_tree_build(&tree,3)); tree.items[4].group=1;
    CHECK(!ach_tree_build(&tree,32));
    tree.count=ACH_ITEM_LIMIT+1; CHECK(!ach_tree_build(&tree,3)); tree.count=7;
    CHECK(ach_tree_build(&tree,3)); tree.selection=(int)tree.view_count; CHECK(!ach_selected_item(&tree));
    tree.selection=0; tree.view[0]=tree.count; CHECK(!ach_selected_item(&tree));
    /* Empty filter has no expandable group and keeps its Close last. */
    ZeroMemory(&tree,sizeof(tree)); tree.loaded=TRUE; tree.count=4;
    tree.items[0]=(AchItem){ACH_FILTER_ALL,0,0,0}; tree.items[1]=(AchItem){ACH_FILTER_UNLOCKED,0,0,0};
    tree.items[2]=(AchItem){ACH_EMPTY,0,0,0}; tree.items[3]=(AchItem){ACH_CLOSE,0,0,0};
    CHECK(ach_tree_build(&tree,31) && !tree.expanded && tree.view_count==4);
    tree.selection=2; CHECK(ach_tree_move(&tree,NAV_RIGHT) && tree.selection==2);
    CHECK(ach_tree_move(&tree,NAV_LEFT) && tree.selection==2);
    CHECK(ach_tree_move(&tree,NAV_LAST) && ach_selected_item(&tree)->kind==ACH_CLOSE);
    /* Maximum supported filtered model fits both collapsed and expanded views. */
    unsigned count=2; tree.rows=ACH_GROUP_LIMIT*ACH_ROW_LIMIT;
    for(unsigned g=0;g<ACH_GROUP_LIMIT;++g) {
        tree.model.group[g].visible_count=ACH_ROW_LIMIT;
        tree.items[count++]=(AchItem){ACH_GROUP,g,100+g,0};
        for(unsigned i=0;i<ACH_ROW_LIMIT;++i) tree.items[count++]=(AchItem){ACH_ROW,g,1000+g*ACH_ROW_LIMIT+i,i};
    }
    tree.items[count++]=(AchItem){ACH_CLOSE,0,0,0}; tree.count=count; tree.selection=0;
    CHECK(ach_tree_build(&tree,0) && tree.view_count==8);
    CHECK(ach_tree_build(&tree,31) && tree.view_count==tree.count && tree.count==1288);
    CHECK(ach_tree_move(&tree,NAV_LAST) && ach_selected_item(&tree)->kind==ACH_CLOSE);
}
