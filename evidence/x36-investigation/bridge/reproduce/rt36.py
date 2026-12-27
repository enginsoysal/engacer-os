import m8
from pathlib import Path
w=Path('../rt36').resolve();w.mkdir(exist_ok=True)
flags='-std=c17 -O2 -ffreestanding -fno-builtin -fno-stack-protector -mno-red-zone -mgeneral-regs-only -Wall -Wextra -Werror -Iinclude -Ibuild/m14-native -Ithird_party/bearssl/inc -Ithird_party/bearssl-port'.split()
flags+=['-DENGINE_M'+str(n) for n in (2,6,71,72,73,74,75,7,8,9,92,10,11,12,13,14)]
m8.runtime(w,m8.pinned_tools(),flags)
