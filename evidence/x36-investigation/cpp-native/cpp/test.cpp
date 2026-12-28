extern "C" void mark(unsigned) noexcept;
extern "C" int payload();
struct Guard { unsigned value; ~Guard() { mark(value); } };
__declspec(noinline) static void produce(int kind){
    Guard g={2};
    mark(1);
    if(kind==1)throw payload();
    if(kind==2)throw 2.5;
}
extern "C" __declspec(noinline) int exercise(int kind){
    try{
       Guard g={3};
       produce(kind);
    }catch(int number){
       mark(4);
       return number;
    }catch(...){
       mark(5);
       return 71;
    }
    mark(6);
    return 17;
}

