#include "wbaes.h"
#include "aes.h"
int main(int argc, char * argv[])
{
    
    u8 decrypted[16];
    u8 decrypted_key[16];
    unsigned char OUT[16];  //用于存储掩码白盒结果
    unsigned char OOUT[16]; //用于存储标准aes结果
    u8 key[16] = {0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c};       //16字节密钥，初始化为全0；实际当中不会在系统环境中出现
    u8 label_key[16] = {0};     //中间密钥，可以是设备的唯一标识符
    unsigned char OUT_key[16]; //用于存储掩码白盒加密后的密钥
    wbaes_gen(label_key);   //生成中间密钥查找表
    wbaes_encrypt(key, OUT_key); //使用掩码白盒加密密钥，实际当中是提前生成这个OUT_key然后存起来的
    

    
    aes_decrypt(OUT_key, decrypted_key, label_key); //使用中间密钥获取原密钥


    unsigned char IN[16] = {0x32,0x43,0xf6,0xa8,0x88,0x5a,0x30,0x8d,0x31,0x31,0x98,0xa2,0xe0,0x37,0x07,0x34};        //16字节明文

    wbaes_gen(decrypted_key);         //生成轮密钥
    wbaes_encrypt(IN, OUT); //使用掩码白盒加密
    printstate(OUT);

    aes_128_encrypt(IN, decrypted_key, OOUT);    //使用标准aes加密
    printstate(OOUT);  //两个输出应该一样，因为掩码白盒只是对标准aes进行了掩码，并没有改变结果

    aes_decrypt(OUT, decrypted, decrypted_key);
    printf("Decrypted:\n");
    for (int i = 0; i < 16; i++)
        printf("%02x", decrypted[i]);
    printf("\n");

    
    return 0;
}