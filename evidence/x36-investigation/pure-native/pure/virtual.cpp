struct Base { Base(); virtual void test() = 0; };
__declspec(noinline) void dispatch(Base* object) { object->test(); }
Base::Base(){dispatch(this);}
struct Concrete final:Base {void test() override {}};
extern "C" void exercise(){ Concrete object; }
