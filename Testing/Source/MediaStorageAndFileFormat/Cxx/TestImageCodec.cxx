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
#include "gdcmSequenceOfFragments.h"
#include "gdcmSmartPointer.h"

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
  image.SetPlanarConfiguration( pc ); // once the syntax is RLE only 0 is accepted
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

// The six RGB pixels as an RLE frame, made by hand (PS 3.5 annex G): one segment for
// each byte of R, then G, then B, the most significant byte first.
template <typename T>
std::vector<char> MakeRLEFrame(const std::vector<T> &values)
{
  const size_t nsegments = 3 * sizeof(T);
  std::vector<char> frame( 64 + 8 * nsegments );
  frame[0] = (char)nsegments;
  for( size_t s = 0; s < nsegments; ++s )
    {
    const size_t offset = 64 + 8 * s;
    frame[4 + 4 * s] = (char)offset;
    const size_t sample = s / sizeof(T);
    const size_t shift = 8 * (sizeof(T) - 1 - s % sizeof(T));
    for( size_t row = 0; row < 2; ++row )
      {
      frame[offset + 4 * row] = 2; // three bytes follow
      for( size_t col = 0; col < 3; ++col )
        {
        frame[offset + 4 * row + 1 + col] = (char)(values[3 * (3 * row + col) + sample] >> shift);
        }
      }
    }
  return frame;
}

template <typename T>
int TestRLEColor()
{
  // Every byte is different:
  std::vector<T> values;
  unsigned char byte = 0;
  for( size_t i = 0; i < 18; ++i )
    {
    T value = 0;
    for( size_t k = 0; k < sizeof(T); ++k ) value = (T)((value << 8) | ++byte);
    values.push_back( value );
    }
  const std::vector<char> frame = MakeRLEFrame( values );
  gdcm::SmartPointer<gdcm::SequenceOfFragments> sq = new gdcm::SequenceOfFragments;
  gdcm::Fragment fragment;
  fragment.SetByteValue( frame.data(), (uint32_t)frame.size() );
  sq->AddFragment( fragment );
  gdcm::DataElement pixeldata( gdcm::Tag(0x7fe0,0x0010) );
  pixeldata.SetValue( *sq );

  // Planar configuration 1, all of R, then G, then B:
  std::vector<T> planes;
  for( size_t i = 0; i < 18; ++i )
    {
    planes.push_back( values[3 * (i % 6) + i / 6] );
    }
  int ret = 0;
  const unsigned short ba = (unsigned short)(8 * sizeof(T));
  for( unsigned int pc = 0; pc < 2; ++pc )
    {
    gdcm::Image image;
    MakeImage( image, gdcm::PixelFormat(3, ba, ba, (unsigned short)(ba - 1), 0), pc,
      gdcm::PhotometricInterpretation::RGB, gdcm::TransferSyntax::RLELossless );
    image.SetDataElement( pixeldata );
    if( image.GetPlanarConfiguration() != pc || !CheckBuffer( image, pc ? planes : values ) )
      {
      std::cerr << "Wrong pixels: RLE, RGB, " << ba << " bits allocated, planar configuration "
        << pc << std::endl;
      ++ret;
      }
    }
  return ret;
}

}

int TestImageCodec(int argc, char *argv[])
{
  (void)argc;
  (void)argv;

  int ret = TestBitsStored();
  ret += TestRLEColor<uint8_t>();
  ret += TestRLEColor<uint16_t>();
  ret += TestRLEColor<uint32_t>();
  return ret;
}
