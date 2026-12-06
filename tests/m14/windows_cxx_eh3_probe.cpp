/* Compiler-emitted x64 EH3 tables, catches and cleanup funclets. */
using Word = unsigned long long;
extern "C" __declspec(dllimport) void ExitProcess(unsigned);
extern "C" __declspec(dllimport) Word GetStdHandle(unsigned);
extern "C" __declspec(dllimport) int WriteFile(Word, const void *, unsigned, unsigned *, void *);

/* The freestanding fixture uses type descriptor names and never calls RTTI methods. */
static void unexpected_rtti_method() { ExitProcess(35); }
extern void (*const type_info_table[])() __asm__("??_7type_info@@6B@");
void (*const type_info_table[])() = {unexpected_rtti_method};

struct Left { int left; };
struct Right { int right; };
struct Payload : Left, Right { int value; };

static volatile unsigned trace;
struct Cleanup {
    unsigned digit;
    ~Cleanup() { trace = trace * 10 + digit; }
};

__declspec(noinline) static void throw_payload(int value)
{
    Cleanup outer{1};
    {
        Cleanup inner{2};
        throw Payload{{15}, {29}, value};
    }
}

extern "C" void entry()
{
    volatile int value = 137;
    int observed = 0;
    try {
        try {
            throw_payload(value);
        } catch (const Right &part) {
#ifdef NEGATIVE_CLEANUP_ORDER
            if (part.right == 29 && trace == 21) {
                static const char message[] = "M14_CXX_EH3_WRONG_ORDER_REJECTED\n";
                unsigned written = 0;
                if (!WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &written, 0)
                    || written != sizeof(message) - 1)
                    ExitProcess(36);
                ExitProcess(31);
            }
#endif
            if (part.right != 29 || trace != 21)
                ExitProcess(31);
            trace = trace * 10 + 3;
            throw;
        } catch (...) {
            ExitProcess(32);
        }
    } catch (const Payload &whole) {
        observed = whole.left + whole.right + whole.value;
    }
    if (trace != 213 || observed != 181)
        ExitProcess(33);
    static const char message[] = "M14_CXX_EH3_PASS\n";
    unsigned written = 0;
    if (!WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &written, 0)
        || written != sizeof(message) - 1)
        ExitProcess(34);
    ExitProcess(0);
}
