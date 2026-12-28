extern "C" __declspec(dllimport) void* __stdcall LocalFree(void*);
void operator delete(void* p) noexcept {LocalFree(p);}
void* operator new(__SIZE_TYPE__,void*p) noexcept{return p;}
class type_info { void* data; char name[1]; public: virtual ~type_info(); };
type_info::~type_info() {}
extern "C" void init(void* storage){new(storage) type_info();}
