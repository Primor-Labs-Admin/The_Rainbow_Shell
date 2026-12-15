/* Data-free, fixed reference hashes from Python hashlib; no gameplay data. */
#include "ct_te_sha256.h"
#include <assert.h>
#include <stdio.h>
int main(void){
  static const struct {size_t n;const char* hex;} vectors[]={
    {0,"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
    {1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"},
    {55,"463eb28e72f82e0a96c0a4cc53690c571281131f672aa229e0d45ae59b598b59"},
    {56,"da2ae4d6b36748f2a318f23e7ab1dfdf45acdc9d049bd80e59de82a60895f562"},
    {57,"2fe741af801cc238602ac0ec6a7b0c3a8a87c7fc7d7f02a3fe03d1c12eac4d8f"},
    {63,"29af2686fd53374a36b0846694cc342177e428d1647515f078784d69cdb9e488"},
    {64,"fdeab9acf3710362bd2658cdc9a29e8f9c757fcf9811603a8c447cd1d9151108"},
    {65,"4bfd2c8b6f1eec7a2afeb48b934ee4b2694182027e6d0fc075074f2fabb31781"},
    {119,"da18797ed7c3a777f0847f429724a2d8cd5138e6ed2895c3fa1a6d39d18f7ec6"},
    {120,"f52b23db1fbb6ded89ef42a23ce0c8922c45f25c50b568a93bf1c075420bbb7c"},
    {127,"92ca0fa6651ee2f97b884b7246a562fa71250fedefe5ebf270d31c546bfea976"},
    {128,"471fb943aa23c511f6f72f8d1652d9c880cfa392ad80503120547703e56a2be5"},
    {129,"5099c6a56203f9687f7d33f4bfdf576d31dc91f6b695ecea38b2770c87631135"},
    {2560,"72f9e8ade88b17fa2205be70f484f10a7b7a6ab6934076fc49e826238e44dbbe"},
    {8192,"25df2449b2e5a35fea14e02a7158e283801a1069c9f84631b9a9dacb2f809a7f"}};
  uint8_t buf[8192];char hex[65];for(size_t i=0;i<sizeof buf;i++)buf[i]=(uint8_t)(i%251);
  for(size_t i=0;i<sizeof vectors/sizeof vectors[0];i++){CtTeSha256Hex(buf,vectors[i].n,hex);assert(!strcmp(hex,vectors[i].hex));}
  puts("R13 SHA256: 15 boundary/reference vectors passed");return 0;
}
