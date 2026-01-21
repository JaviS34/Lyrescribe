/* =========================================================================================

   This is an auto-generated file: Any edits you make may be overwritten!

*/

#pragma once

namespace BinaryData
{
    extern const char*   pauseButton_png;
    const int            pauseButton_pngSize = 18974;

    extern const char*   playButtonWhite_png;
    const int            playButtonWhite_pngSize = 19391;

    extern const char*   stopButton_png;
    const int            stopButton_pngSize = 15079;

    extern const char*   Lyrescribe_logo_svg;
    const int            Lyrescribe_logo_svgSize = 1586;

    extern const char*   playButton_png;
    const int            playButton_pngSize = 21194;

    extern const char*   Lyrescribe_icon_png;
    const int            Lyrescribe_icon_pngSize = 176457;

    // Number of elements in the namedResourceList and originalFileNames arrays.
    const int namedResourceListSize = 6;

    // Points to the start of a list of resource names.
    extern const char* namedResourceList[];

    // Points to the start of a list of resource filenames.
    extern const char* originalFilenames[];

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding data and its size (or a null pointer if the name isn't found).
    const char* getNamedResource (const char* resourceNameUTF8, int& dataSizeInBytes);

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding original, non-mangled filename (or a null pointer if the name isn't found).
    const char* getNamedResourceOriginalFilename (const char* resourceNameUTF8);
}
