#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdio.h>
#include <string.h>
// Display memory dump file.
// First three words are load address, last address, start address.

char *instr[64] =  {
  "HLT"     /* 00 */
 ,"BRU"     /* 01 */
 ,"EOM"     /* 02 */
 ,"003"     /* 03 */
 ,"004"     /* 04 */
 ,"005"     /* 05 */
 ,"EOD"     /* 06 */
 ,"007"     /* 07 */
 ,"MIY"     /* 10 */
 ,"BRI"     /* 11 */
 ,"MIW"     /* 12 */
 ,"POT"     /* 13 */
 ,"ETR"     /* 14 */
 ,"015"     /* 15 */
 ,"MRG"     /* 16 */
 ,"EOR"     /* 17 */
 ,"NOP"     /* 20 */
 ,"021"     /* 21 */
 ,"OVX"     /* 22 */
 ,"EXU"     /* 23 */
 ,"024"     /* 24 */
 ,"025"     /* 25 */
 ,"026"     /* 26 */
 ,"027"     /* 27 */
 ,"YIM"     /* 30 */
 ,"031"     /* 31 */
 ,"WIM"     /* 32 */
 ,"PIN"     /* 33 */
 ,"034"     /* 34 */
 ,"STA"     /* 35 */
 ,"STB"     /* 36 */
 ,"STX"     /* 37 */
 ,"SKS"     /* 40 */
 ,"BRX"     /* 41 */
 ,"042"     /* 42 */
 ,"BRM"     /* 43 */
 ,"044"     /* 44 */
 ,"045"     /* 45 */
 ,"CPX"     /* 46 */
 ,"047"     /* 47 */
 ,"SKE"     /* 50 */
 ,"BRR"     /* 51 */
 ,"SKB"     /* 52 */
 ,"SKN"     /* 53 */
 ,"SUB"     /* 54 */
 ,"ADD"     /* 55 */
 ,"SUC"     /* 56 */
 ,"ADC"     /* 57 */
 ,"SKR"     /* 60 */
 ,"MIN"     /* 61 */
 ,"XMA"     /* 62 */
 ,"ADM"     /* 63 */
 ,"MUL"     /* 64 */
 ,"DIV"     /* 65 */
 ,"RSH"     /* 66 */
 ,"LSH"     /* 67 */
 ,"SKM"     /* 70 */
 ,"LDX"     /* 71 */
 ,"SKA"     /* 72 */
 ,"SKG"     /* 73 */
 ,"SKD"     /* 74 */
 ,"LDB"     /* 75 */
 ,"LDA"     /* 76 */
 ,"EAX"};   /* 77 */

char chrtbl[128] =  {
    ' ', '!', '"', '#', '$', '%', '&','\'', '(', ')', '*', '+', ',', '-', '.', '/',       /* 00 */
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', ':', ';', '<', '=', '>', '?',       /* 10 */
    '@', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',       /* 20 */
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '[','\\', ']', '^', '.',       /* 30 */
    '_', 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o',       /* 40 */
    'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', '{', '|', '.', '.', '>',       /* 50 */
    '.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.','.', '.', '.', '.', '.',        /* 60 */
    '.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.'};      /* 70 */

FILE *infile, *outfile;

#define usr_mask   040000000
#define idx_mask   020000000
#define pop_mask   010000000
#define tag_mask   (usr_mask | idx_mask | pop_mask)
#define op_mask    007700000
#define ind_mask   000040000
#define adr_mask   000037777

#define eof 027657537

unsigned int get24(){
unsigned int i;

  i = fgetc(infile);
  i = i<<8 | fgetc(infile);
  i = i<<8 | fgetc(infile);
  return(i);
}

main(int argc, char *argv[])
{
  unsigned int i,n;
  unsigned int first, last, start;
  int skip = 0;
  int strict = 0;

  if (argc < 3 || argc > 4)
  {
    printf("Too few/many arguments\nUsage: 940instr binfile textfile [all] [strict]\n");
    return 1;
  }

  infile = fopen(argv[1], "rb");
  if (!infile)
  {
    printf("Cannot open binfile: %s\n", argv[1]);
    return 1;
  }

  if (argc == 4)
  {
    if (!strcmp(argv[3], "all"))
      skip = 1;
    else if (!strcmp(argv[3], "strict"))
      strict = 1;
    else
    {
      printf("Command line third arg must be <all> or <strict> or absent.\n");
      return 1;
    }
  }

  if (skip)
  {
    first = 0;
    last = 017777777777;
  }
  else
  {
    first = get24();
    last = get24();
    start = get24();

    if (feof(infile) || first>037777 || last>037777 || last<=first)
      return 1;

    if (strict && !(first<=start && start<=last))
      return 1;
  }

  outfile = fopen(argv[2], "w");
  if (!outfile)
  {
    printf("Cannot open textfile: %s\n", argv[2]);
    return 1;
  }

  if (!skip)
    fprintf(outfile,"first=%05o, last=%05o, start=%05o\n",first,last,start);

  n = first;

  do
  {
    i = get24();
    if (feof(infile))
      break;

    if (n<=last || i!=eof)
    {
	  unsigned char s[3];
	  int j;
	  for (j=2; j>=0; j--)
	  {
		s[j] = (i >> (j*8));		  			    /* map printable chars     */
		s[j] = s[j] <= 0137 ? s[j] += 040 : '.';    /* from int. to ext. ASCII */
	  }

      if (i & tag_mask)
        fprintf(outfile,"%05o   %s%c  %05o,%1d    * %08o  %c%c%c  %c%c%c%c\n"
              ,n,instr[(i&op_mask)>>15],i&ind_mask?'*':' ',i&adr_mask,(i&tag_mask)>>21,i
              ,s[2],s[1],s[0]
			  ,chrtbl[(i>>18)&077],chrtbl[(i>>12)&077],chrtbl[(i>>6)&077],chrtbl[i&077]);
      else
        fprintf(outfile,"%05o   %s%c  %05o      * %08o  %c%c%c  %c%c%c%c\n"
              ,n,instr[(i&op_mask)>>15],i&ind_mask?'*':' ',i&adr_mask,i
              ,s[2],s[1],s[0]
              ,chrtbl[(i>>18)&077],chrtbl[(i>>12)&077],chrtbl[(i>>6)&077],chrtbl[i&077]);
    }
    n++;
  } while(!feof(infile));

  fclose(infile);
  fclose(outfile);
}
