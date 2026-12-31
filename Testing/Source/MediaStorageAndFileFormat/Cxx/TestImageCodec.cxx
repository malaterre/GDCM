/*=========================================================================

  Program: GDCM (Grassroots DICOM). A DICOM library

  Copyright (c) 2006-2011 Mathieu Malaterre
  All rights reserved.
  See Copyright.txt or http://gdcm.sourceforge.net/Copyright.html for details.

     This software is distributed WITHOUT ANY WARRANTY; without even
     the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
     PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "gdcmImageCodec.h"
#include "gdcmImage.h"

#include <iostream>
#include <vector>

namespace
{

// An image of 3 x 2 pixels
void MakeImage(gdcm::Image &image, gdcm::PixelFormat const &pf, unsigned int pc,
  gdcm::PhotometricInterpretation const &pi, gdcm::TransferSyntax const &ts)
{
  const unsigned int dims[2] = { 3, 2 };
  image.SetNumberOfDimensions( 2 );
  image.SetDimensions( dims );
  image.SetPixelFormat( pf );
  image.SetPlanarConfiguration( pc );
  image.SetPhotometricInterpretation( pi );
  image.SetTransferSyntax( ts );
}

template <typename T>
bool CheckBuffer(const gdcm::Image &image, const std::vector<T> &expected)
{
  if( image.GetBufferLength() != expected.size() * sizeof(T) ) return false;
  std::vector<T> buffer( expected.size() );
  return image.GetBuffer( (char*)buffer.data() ) && buffer == expected;
}

// 32 bits allocated, fewer bits stored
int TestBitsStored()
{
  int ret = 0;
  for( unsigned short bs = 2; bs < 32; ++bs )
    {
    const uint32_t mask = 0xffffffff >> (32 - bs);
    const uint32_t sign = (uint32_t)1 << (bs - 1);
    // the last one has something in the unused bits
    const uint32_t input[6] = { 0, sign - 1, sign, mask, 0x5aa5933c & mask, 0xa55a3cc3 };
    const std::vector<uint32_t> values( input, input + 6 );
    std::vector<uint32_t> asunsigned, assigned;
    for( size_t i = 0; i < values.size(); ++i )
      {
      asunsigned.push_back( values[i] & mask );
      assigned.push_back( values[i] & sign ? values[i] | ~mask : values[i] & mask );
      }
    for( unsigned short pr = 0; pr < 2; ++pr )
      {
      gdcm::Image image;
      MakeImage( image, gdcm::PixelFormat(1, 32, bs, (unsigned short)(bs - 1), pr), 0,
        gdcm::PhotometricInterpretation::MONOCHROME2, gdcm::TransferSyntax::ExplicitVRLittleEndian );
      gdcm::DataElement pixeldata( gdcm::Tag(0x7fe0,0x0010) );
      pixeldata.SetByteValue( (const char*)values.data(), (uint32_t)(values.size() * sizeof(uint32_t)) );
      image.SetDataElement( pixeldata );
      if( !CheckBuffer( image, pr ? assigned : asunsigned ) )
        {
        std::cerr << "Wrong pixels: 32 bits allocated, " << bs << " stored, "
          << (pr ? "signed" : "unsigned") << std::endl;
        ++ret;
        }
      }
    }
  return ret;
}

}

int TestImageCodec(int argc, char *argv[])
{
  (void)argc;
  (void)argv;

  return TestBitsStored();
}
