// Shared protocols and synthetic factory inputs. No transport is opened.
void RunConnectors(unsigned count) {
    RegisterProtocol();
    CheckNull();
    static const int protocols[]={0,1,2,3,4,5,-1,65536};
    for (unsigned i=0;i<count;++i) {
        const int protocol=protocols[i%8];
        const uint16_t port=uint16_t(i*257+((i&16)?65535:0));
        Select(protocol,port,(i%24)/8);
    }
}
