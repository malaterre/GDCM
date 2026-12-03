/*=========================================================================

  Program: GDCM (Grassroots DICOM). A DICOM library

  Copyright (c) 2006-2011 Mathieu Malaterre
  All rights reserved.
  See Copyright.txt or http://gdcm.sourceforge.net/Copyright.html for details.

     This software is distributed WITHOUT ANY WARRANTY; without even
     the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
     PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "gdcmFileMetaInformation.h"

#include "gdcmReader.h"

#include <iostream>
#include <sstream>
#include <string>

// Preamble, "DICM" and a File Meta Information whose second element,
// (0002,0001), declares 0xFFFFFFFE bytes while the stream only holds two.
static std::string MakeTruncatedMeta(bool isexplicit)
{
  std::string s(128, '\0');
  s += "DICM";
  // (0002,0000) File Meta Information Group Length
  s += std::string("\x02\x00\x00\x00", 4);
  s += isexplicit ? std::string("UL\x04\x00", 4) : std::string("\x04\x00\x00\x00", 4);
  s += std::string("\x0e\x00\x00\x00", 4);
  // (0002,0001) File Meta Information Version
  s += std::string("\x02\x00\x01\x00", 4);
  if( isexplicit ) s += std::string("OB\x00\x00", 4);
  s += std::string("\xfe\xff\xff\xff", 4);
  s += std::string("\x00\x01", 2);
  return s;
}

// The value is not in the stream: the element cannot be read (and must not
// be allocated), whether the File Meta Information is explicit or implicit.
static int TestTruncatedMeta(bool isexplicit)
{
  const std::string s = MakeTruncatedMeta(isexplicit);
  const gdcm::Tag version(0x0002,0x0001);

  std::istringstream is(s, std::ios::binary);
  gdcm::Reader reader;
  reader.SetStream(is);
  if( reader.Read() )
    {
    std::cerr << "Read a truncated File Meta Information, explicit: " << isexplicit << std::endl;
    return 1;
    }
  if( reader.GetFile().GetHeader().FindDataElement(version) )
    {
    std::cerr << "Found a truncated element, explicit: " << isexplicit << std::endl;
    return 1;
    }
  return 0;
}

int TestFileMetaInformationTruncated(int, char *[])
{
  int ret = 0;
  ret += TestTruncatedMeta(true);
  ret += TestTruncatedMeta(false);

  // The File Meta Information on its own, past the preamble
  std::istringstream is(MakeTruncatedMeta(true), std::ios::binary);
  is.seekg(132);
  gdcm::FileMetaInformation header;
  try
    {
    header.Read(is);
    std::cerr << "Read a truncated File Meta Information" << std::endl;
    ++ret;
    }
  catch( std::exception & )
    {
    }

  return ret;
}
