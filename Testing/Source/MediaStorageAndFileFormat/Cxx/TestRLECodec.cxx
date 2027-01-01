/*=========================================================================

  Program: GDCM (Grassroots DICOM). A DICOM library

  Copyright (c) 2006-2011 Mathieu Malaterre
  All rights reserved.
  See Copyright.txt or http://gdcm.sourceforge.net/Copyright.html for details.

     This software is distributed WITHOUT ANY WARRANTY; without even
     the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
     PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "gdcmRLECodec.h"
#include "gdcmByteValue.h"
#include "gdcmDataElement.h"
#include "gdcmSequenceOfFragments.h"

#include <cstring>
#include <iostream>
#include <vector>

namespace
{

// Compress an 8-bit image, check the size and the start of the RLE frame, then
// uncompress it again.
bool TestRoundTrip(const char *name, const std::vector<char> &pixels,
  unsigned int columns, size_t compressedsize)
{
  const unsigned int dims[3] = { columns, (unsigned int)pixels.size() / columns, 1 };
  gdcm::RLECodec codec;
  codec.SetNumberOfDimensions( 2 );
  codec.SetDimensions( dims );
  codec.SetPlanarConfiguration( 0 );
  codec.SetPhotometricInterpretation( gdcm::PhotometricInterpretation::MONOCHROME2 );
  codec.SetPixelFormat( gdcm::PixelFormat::UINT8 );
  codec.SetBufferLength( (unsigned long)pixels.size() );

  gdcm::DataElement in( gdcm::Tag(0x7fe0,0x0010) );
  in.SetByteValue( pixels.data(), (uint32_t)pixels.size() );
  gdcm::DataElement compressed( gdcm::Tag(0x7fe0,0x0010) );
  if( !codec.Code( in, compressed ) )
    {
    std::cerr << name << ": could not compress" << std::endl;
    return false;
    }

  const gdcm::ByteValue *frame = compressed.GetSequenceOfFragments()->GetFragment(0).GetByteValue();
  // One segment, it starts after the header of 64 bytes (both little endian):
  const char header[8] = { 1, 0, 0, 0, 64, 0, 0, 0 };
  if( frame->GetLength() != compressedsize
    || memcmp( frame->GetPointer(), header, sizeof(header) ) != 0 )
    {
    std::cerr << name << ": wrong RLE frame, " << frame->GetLength() << " bytes" << std::endl;
    return false;
    }

  gdcm::DataElement out( gdcm::Tag(0x7fe0,0x0010) );
  if( !codec.Decode( compressed, out ) )
    {
    std::cerr << name << ": could not uncompress" << std::endl;
    return false;
    }
  const gdcm::ByteValue *bv = out.GetByteValue();
  if( bv->GetLength() != pixels.size()
    || memcmp( bv->GetPointer(), pixels.data(), pixels.size() ) != 0 )
    {
    std::cerr << name << ": wrong pixels" << std::endl;
    return false;
    }
  return true;
}

}

int TestRLECodec(int, char *[])
{
  int ret = 0;
  // Compress a black images: should give a good result
  const unsigned int columns = 128;
  const unsigned int rows = 4;
  std::vector<char> pixels( columns * rows, 0 );
  if( !TestRoundTrip( "black", pixels, columns, 64 + rows * 2 ) ) ++ret;

  // Compress a checkboard (black/white alternate). Should give a mediocre result
  for( unsigned int i = 0; i < pixels.size(); ++i )
    {
    pixels[i] = (i / columns + i) % 2 ? (char)255 : 0;
    }
  if( !TestRoundTrip( "checkboard", pixels, columns, 64 + rows * (1 + columns) ) ) ++ret;

  return ret;
}
