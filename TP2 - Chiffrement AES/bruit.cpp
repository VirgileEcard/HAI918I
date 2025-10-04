// substitution.cpp : chiffre une image en niveaux de gris par substitution selon une clé 8 bits

#include <algorithm>
#include <bitset>
#include <stdio.h>
#include <math.h>
#include <iostream>
#include <random>
#include <vector>
#include <time.h>

#include "lib/image_ppm.h"
#include "lib/AES.hpp"

int toIndex(int i, int j, int width, int height) {
    return i * width + j;
}

OCTET randomBit(){
  switch(rand() % 8){
    case 0 :
      return 0b00000001;
    case 1 :
      return 0b00000010;
    case 2 :
      return 0b00000100;
    case 3 :
      return 0b00001000;
    case 4 :
      return 0b00010000;
    case 5 :
      return 0b00100000;
    case 6 :
      return 0b01000000;
    case 7 :
      return 0b10000000;
  }
}



int main(int argc, char* argv[])
{
  char cNomImgLue[250], cNomImgEcrite[250];
  int nH, nW, nTaille;
  int tailleCle;
  
  if (argc != 3) 
  {
    printf("Usage: ImageIn.pgm ImageOut.pgm\n"); 
    exit (1) ;
  }
   
  sscanf (argv[1],"%s",cNomImgLue) ;
  sscanf (argv[2],"%s",cNomImgEcrite);

  OCTET *ImgIn, *ImgOut;
   
  lire_nb_lignes_colonnes_image_pgm(cNomImgLue, &nH, &nW);
  if ((nH%4)||(nW%4) )
  {
    printf("Image dimensions have to be multiples of 4\n"); 
    exit (1) ;
  }

  nTaille = nH * nW;
  
  allocation_tableau(ImgIn, OCTET, nTaille);
  lire_image_pgm(cNomImgLue, ImgIn, nH * nW);
  allocation_tableau(ImgOut, OCTET, nTaille);

  int hBlocs = nH/4;
  int wBlocs = nW/4;  

  srand(time(NULL));

  for (int iBloc = 0; iBloc < hBlocs; ++iBloc){
    for (int jBloc = 0; jBloc < wBlocs; ++jBloc){
      int randomInt = rand();
      if(randomInt%5==0){
        for (int i = 0; i < 4; ++i)
        {
          for(int j = 0; j < 4; ++j)
          {
            int imgIndex = toIndex(iBloc*4 + i, jBloc*4 + j, nW, nH);
            int blocIndex = toIndex(i, j, 4, 4);
            if(blocIndex == (randomInt%16)){
              OCTET noise = (randomBit())^255;
              OCTET noisyPixel = ImgIn[imgIndex] & noise;
              ImgOut[imgIndex] = noisyPixel;
            }
            else
              ImgOut[imgIndex] = ImgIn[imgIndex];
          }
        }
      }
      else{
        for (int i = 0; i < 4; ++i)
        {
          for(int j = 0; j < 4; ++j)
          {
            int imgIndex = toIndex(iBloc*4 + i, jBloc*4 + j, nW, nH);
            ImgOut[imgIndex] = ImgIn[imgIndex];
          }
        }
      }
    }
  }

  ecrire_image_pgm(cNomImgEcrite, ImgOut,  nH, nW);
  free(ImgIn); free(ImgOut);

  return 1;
}