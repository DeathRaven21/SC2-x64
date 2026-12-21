namespace access_test {
static int Run(int count) {
    static const char* const values[]={"nil","true","false","0","-14.25","'0'","'hello'","{}",
                                       "function() return 1 end","{ t=2 }","''"};
    const int targets[]={-2,1,0,-3,3,-1};
    for (int i=0;i<count;++i) {
        Metadata(i%19);
        Evaluate(values[i%11],targets[(i/3)%6]);
    }
    return 0;
}
} // namespace access_test
