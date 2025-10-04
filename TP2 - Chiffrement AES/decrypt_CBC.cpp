// substitution.cpp : chiffre une image en niveaux de gris par substitution selon une clé 8 bits

#include <algorithm>
#include <bitset>
#include <stdio.h>
#include <math.h>
#include <iostream>
#include <random>
#include <vector>

#include "lib/image_ppm.h"
#include "lib/AES.hpp"

int toIndex(int i, int j, int width, int height) {
    return i * width + j;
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

  OCTET data[16];
/*
  for (int i = 0; i < 4; ++i)
  {
    for(int j = 0; j < 4; ++j)
    {
      data[(i*4) + j] = ImgIn[(i*nW) + j];
    }
  }
*/
/*
  unsigned char data[16] = {
    0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
    0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
  };
*/

  unsigned char key[] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
  };

  unsigned char init_vector[] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
  };

  Cipher::Aes<128> aes(key);
  //aes.encrypt_block(data); // data is now encrypted in-place.

  for (int iBloc = 0; iBloc < hBlocs; ++iBloc){
    for (int jBloc = 0; jBloc < wBlocs; ++jBloc){
      for (int i = 0; i < 4; ++i)
      {
        for(int j = 0; j < 4; ++j)
        {
          int imgIndex = toIndex(iBloc*4 + i, jBloc*4 + j, nW, nH);
          data[(i*4) + j] = ImgIn[imgIndex]/*^init_vector[(i*4) + j]*/;
        }
      }

      aes.decrypt_block(data);
      //std::cout << "Bloc "<<iBloc<<", "<<jBloc<<" chiffre"<<std::endl;

      for (int i = 0; i < 4; ++i)
      {
        for(int j = 0; j < 4; ++j)
        {
          int imgIndex = toIndex(iBloc*4 + i, jBloc*4 + j, nW, nH);

          ImgOut[imgIndex] = data[(i*4) + j]^init_vector[(i*4) + j];
          init_vector[(i*4) + j] = ImgIn[imgIndex];
        }
      }
    }
  }

//  aes.decrypt_block(data); // data is now decrypted in-place.


  ecrire_image_pgm(cNomImgEcrite, ImgOut,  nH, nW);
  free(ImgIn); free(ImgOut);

  return 1;
}