/* The route is confirmed using stable surface identities and fresh states. */
static BOOL s67_ack_node(const S67SurfaceNode *before,const S67SurfaceNode *after,BOOL opening) {
    if(opening && !before->address)return after->address && after->state==S67_SHOWN;
    return before->address && after->address==before->address && after->parent==before->parent &&
        after->context==before->context && after->root==before->root && after->state==(opening?S67_SHOWN:S67_HIDDEN);
}
