/* The activation check of World Conquest: works out the code that belongs to
   this system's registration number.  Included by CHRCONQ.C. */

#define DIGIT(n)    bturno[code_table[n]]
#define FACTOR(n)   code_table[n]

void make_code(void)               /* fills in valid_code                  */
{
     char code[9];

     code[0]=(DIGIT(0)*DIGIT(1)*FACTOR(2)+DIGIT(3))%26+'A';
     code[1]=(DIGIT(4)*FACTOR(5)+DIGIT(6)*FACTOR(7)+DIGIT(8)*FACTOR(9))%26+'A';
     code[2]=(DIGIT(10)*FACTOR(11)+DIGIT(12)*DIGIT(13)+FACTOR(14))%26+'A';
     code[3]=(DIGIT(15)+DIGIT(16)+DIGIT(17)+DIGIT(18)*FACTOR(19))%26+'A';
     code[4]=(DIGIT(20)+DIGIT(21)*FACTOR(22)+DIGIT(23))%26+'A';
     code[5]=(DIGIT(24)*FACTOR(25)+DIGIT(26)+FACTOR(27))%26+'A';
     code[6]=(DIGIT(28)*DIGIT(29))%26+'A';
     code[7]=(DIGIT(30)+DIGIT(31)*DIGIT(32))%26+'A';
     code[8]='\0';
     strcpy(valid_code,code);
}
