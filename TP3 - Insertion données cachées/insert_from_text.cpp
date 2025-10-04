// substitution.cpp : chiffre une image en niveaux de gris par substitution selon une clé 8 bits

#include <algorithm>
#include <bitset>
#include <stdio.h>
#include <math.h>
#include <iostream>
#include <random>
#include <vector>
#include <time.h>
#include <fstream>

#include "lib/image_ppm.h"

OCTET getBit(OCTET o, int pos)
{
  switch(pos){
    case 0 :
      return o&0b00000001;
    case 1 :
      return o&0b00000010;
    case 2 :
      return o&0b00000100;
    case 3 :
      return o&0b00001000;
    case 4 :
      return o&0b00010000;
    case 5 :
      return o&0b00100000;
    case 6 :
      return o&0b01000000;
    case 7 :
      return o&0b10000000;
    default :
      std::cout<<"pos doit etre compris entre 0 et 7"<<std::endl;
      return 0;
  }
}

OCTET insertBit(OCTET o, OCTET msg, int pos)
{
  o &= ~(1 << pos); //on supprime le bit a pos s'il est 1
  o |= (msg << pos); //on insere msg

  return o;
}

void readMessage(char cNomTxt[], OCTET Message[], int maxMessageSize) {
    std::ifstream file(cNomTxt, std::ios::binary);  // open text file
    if (!file) {
        std::cerr << "Error: cannot open file " << cNomTxt << std::endl;
        return;
    }

    char ch;
    int index = 0;

    // Read each character
    while ((file.get(ch))&&(index<maxMessageSize)) {
        unsigned char c = static_cast<unsigned char>(ch);

        // Convert char into 8 bits and store them
        for (int i = 7; i >= 0; --i) {
            Message[index++] = (c >> i) & 1; // store bit as 0 or 1
        }
    }

    file.close();
}

int main(int argc, char* argv[])
{
  char cNomImgLue[250], cNomImgEcrite[250], cNomTxt[250];
  int nH, nW, nTaille;
  int tailleCle;
  
  if (argc != 4) 
  {
    printf("Usage: ImageIn.pgm ImageOut.pgm TexteMessage.txt\n"); 
    exit (1) ;
  }
   
  sscanf (argv[1],"%s",cNomImgLue) ;
  sscanf (argv[2],"%s",cNomImgEcrite);
  sscanf (argv[3],"%s",cNomTxt);


  OCTET *ImgIn, *ImgOut;
   
  lire_nb_lignes_colonnes_image_pgm(cNomImgLue, &nH, &nW);
  nTaille = nH * nW;
  
  allocation_tableau(ImgIn, OCTET, nTaille);
  lire_image_pgm(cNomImgLue, ImgIn, nH * nW);
  allocation_tableau(ImgOut, OCTET, nTaille);

  OCTET msg[nTaille]{0};
  readMessage(cNomTxt, msg, nTaille);

  std::cout<<"Message a inserer en clair"<<std::endl;
  for(int i = 0; i < 150; i++){
    std::bitset<8> a(msg[i]);
    std::cout<<a[0];
  }  
  std::cout<<std::endl;

  srand(0);
  for (int i = 0; i < nTaille; ++i)
  {
    msg[i] ^= (rand()%2);
  }

  for (int i = 0; i < nTaille; ++i)
  { 
    ImgOut[i] = insertBit(ImgIn[i], msg[i], 0);
  }

  std::cout<<"Message a inserer chiffre"<<std::endl;
  for(int i = 0; i < 150; i++){
    std::bitset<8> a(msg[i]);
    std::cout<<a[0];
  }  
  std::cout<<std::endl;

  ecrire_image_pgm(cNomImgEcrite, ImgOut,  nH, nW);
  free(ImgIn); free(ImgOut);

  return 1;
}