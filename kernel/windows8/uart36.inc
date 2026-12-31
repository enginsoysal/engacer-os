/* Standard secondary 16550-compatible port. The primary debug UART is
 * never exposed. Only one live installation may hold the device. */
#define UART_BASE36 0x2f8
typedef struct {
 uint32_t length,baud,flags;
 uint16_t reserved,xon,xoff;
 uint8_t bits,parity,stop,chars[5];
 uint16_t reserved2;
} dcb36;
_Static_assert(sizeof(dcb36)==28,"DCB ABI");
static struct {
 uint64_t handle,serial;
 unsigned slot,access,timeouts[5];
 uint8_t line,interrupt,modem,low,high;
 dcb36 state;
} uart36;
static uint8_t uart_read36(unsigned reg){return in8(UART_BASE36+reg);}
static void uart_write36(unsigned reg,uint8_t value){out8(UART_BASE36+reg,value);}
static void release_uart36(unsigned slot){
 if(!uart36.handle||uart36.slot!=slot)return;
 uart_write36(3,0x80);
 uart_write36(0,uart36.low);uart_write36(1,uart36.high);
 uart_write36(3,uart36.line&127);uart_write36(4,uart36.modem);
 uart_write36(1,uart36.interrupt);uart_write36(3,uart36.line);
 uart36.handle=0;
}
static unsigned uart_config36(const dcb36*d){
 if(!d->baud||115200%d->baud||115200/d->baud>65535||
    d->bits<5||d->bits>8||d->parity>4||d->stop>2||
    (d->stop==1&&d->bits!=5)||(d->stop==2&&d->bits==5)||!(d->flags&1))return 87;
 /* Hardware line format and direct DTR/RTS. No software flow control. */
 if(d->flags&~0x1013u)return 50;
 unsigned divisor=115200/d->baud;
 uint8_t line=(d->bits-5)|(d->stop?4:0)|(d->parity?8|((d->parity-1)<<4):0);
 uint8_t modem=((d->flags>>4)&1)|((d->flags>>11)&2);
 uart_write36(3,0x80);uart_write36(0,divisor);uart_write36(1,divisor>>8);
 unsigned actual=uart_read36(0)|(uart_read36(1)<<8);
 uart_write36(3,line);uart_write36(4,modem);
 if(actual!=divisor||uart_read36(3)!=line||(uart_read36(4)&3)!=modem)return 31;
 uart36.state=*d;return 0;
}
static int64_t uart_operation36(unsigned op,uint64_t token,uint64_t ptr,uint64_t bytes){
 if(!op){
  if(!token||(token&~UINT64_C(3)))return -87;
  if(uart36.handle&&!device_space_installation_current1413(spaces142[uart36.slot]))
   release_uart36(uart36.slot);
  if(uart36.handle)return -5;
  uint8_t saved=uart_read36(7);
  uart_write36(7,0x55);unsigned first=uart_read36(7);
  uart_write36(7,0xaa);unsigned second=uart_read36(7);uart_write36(7,saved);
  if(first!=0x55||second!=0xaa||uart_read36(5)==255)return -2;
  if(uart36.serial==UINT64_C(0xffffffffffff))return -8;
  uart36.slot=active_space142;uart36.access=(unsigned)token;
  uart36.handle=UINT64_C(0x434d000000000000)|++uart36.serial;
  uart36.line=uart_read36(3);uart36.modem=uart_read36(4);
  uart_write36(3,uart36.line&127);uart36.interrupt=uart_read36(1);uart_write36(1,0);
  uart_write36(3,0x80);uart36.low=uart_read36(0);uart36.high=uart_read36(1);
  memset(uart36.timeouts,0,sizeof(uart36.timeouts));
  dcb36 initial={.length=28,.baud=115200,.bits=8,.flags=1};
  unsigned err=uart_config36(&initial);
  if(err){release_uart36(active_space142);return -(int64_t)err;}
  return (int64_t)uart36.handle;
 }
 if(!token||token!=uart36.handle||uart36.slot!=active_space142)return -6;
 if(op==1){release_uart36(active_space142);return 0;}
 if(op==2||op==3){
  dcb36 state;
  if(user8(ptr,&state,sizeof(state),0))return -998;
  if(state.length!=28)return -87;
  if(op==3)return -(int64_t)uart_config36(&state);
  return user8(ptr,&uart36.state,sizeof(state),1)?-998:0;
 }
 if(op==4)return user8(ptr,uart36.timeouts,20,1)?-998:0;
 if(op==5){
  unsigned t[5];if(user8(ptr,t,sizeof(t),0))return -998;
  if(t[0]==UINT32_MAX&&t[2]==UINT32_MAX)return -87;
  memcpy(uart36.timeouts,t,sizeof(t));return 0;
 }
 if(op==8)return 0;
 unsigned writing=op==7;
 if(!(uart36.access&(writing?2:1)))return -5;
 if(bytes>128)return -87;
 if(bytes&&!user_access142(ptr,bytes,writing?1:2))return -998;
 uint8_t data[128];unsigned done=0;
 if(writing&&bytes&&user8(ptr,data,(unsigned)bytes,0))return -998;
 while(done<bytes){
  unsigned status=uart_read36(5);
  if(status==255)return -31;
  if(!(status&(writing?32:1)))break;
  if(writing)uart_write36(0,data[done]);else data[done]=uart_read36(0);
  ++done;
 }
 if(!writing&&done&&user8(ptr,data,done,1))return -998;
 return done;
}
