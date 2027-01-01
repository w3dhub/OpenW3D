/*
**	Command & Conquer Renegade(tm)
**	Copyright 2025 Electronic Arts Inc.
**	Copyright 2025-2027 OpenW3D Contributors
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/****************************************************************************
*
* FILE
*     $Archive: /Commando/Code/BinkMovie/subtitleparser.cpp $
*
* DESCRIPTION
*     Subtitling control file parser
*
* PROGRAMMER
*     Denzil E. Long, Jr.
*
* VERSION INFO
*     $Author: Denzil_l $
*     $Modtime: 1/12/02 9:27p $
*     $Revision: 2 $
*
****************************************************************************/

#include "subtitleparser.h"
#include "subtitle.h"
#include "straw.h"
#include "readline.h"
#include "trim.h"
#include "unichar.h"
#include <stdlib.h>

// Subtitle control file parsing tokens
#define BEGINMOVIE_TOKEN U_CHAR("BeginMovie")
#define ENDMOVIE_TOKEN   U_CHAR("EndMovie")
#define TIMEBIAS_TOKEN   U_CHAR("TimeBias")
#define TIME_TOKEN       U_CHAR("Time")
#define DURATION_TOKEN   U_CHAR("Duration")
#define POSITION_TOKEN   U_CHAR("Position")
#define COLOR_TOKEN      U_CHAR("Color")
#define TEXT_TOKEN       U_CHAR("Text")

unsigned int DecodeTimeString(unichar_t* string);
void Parse_Time(unichar_t* string, SubTitleClass* subTitle);
void Parse_Duration(unichar_t* string, SubTitleClass* subTitle);
void Parse_Position(unichar_t* string, SubTitleClass* subTitle);
void Parse_Color(unichar_t* string, SubTitleClass* subTitle);
void Parse_Text(unichar_t* string, SubTitleClass* subTitle);

SubTitleParserClass::TokenHook SubTitleParserClass::mTokenHooks[] =
{
	{TIME_TOKEN, Parse_Time},
	{DURATION_TOKEN, Parse_Duration},
	{POSITION_TOKEN, Parse_Position},
	{COLOR_TOKEN, Parse_Color},
	{TEXT_TOKEN, Parse_Text},
	{nullptr, nullptr}
};

/******************************************************************************
*
* NAME
*     SubTitleParserClass::SubTitleParserClass
*
* DESCRIPTION
*
* INPUTS
*     Input - Control file input stream.
*
* RESULTS
*     NONE
*
******************************************************************************/

SubTitleParserClass::SubTitleParserClass(Straw& input)
	:
	mInput(input),
	mLineNumber(0)
{
	// Check for Unicode byte-order mark.
	// All Unicode plaintext files are prefixed with the byte-order mark U+FEFF
	// or its mirror U+FFFE. This mark is  used to indicate the byte order of a
	// text stream.
	unichar_t byteOrderMark = 0;
	mInput.Get(&byteOrderMark, sizeof(unichar_t));
	WWASSERT(byteOrderMark == 0xFEFF);

	if (byteOrderMark != 0xFEFF) {
		WWDEBUG_SAY(("Error: Subtitle control file is not unicode!\n"));
	}
}


/******************************************************************************
*
* NAME
*     SubTitleParserClass::~SubTitleParserClass
*
* DESCRIPTION
*
* INPUTS
*     NONE
*
* RESULTS
*     NONE
*
******************************************************************************/

SubTitleParserClass::~SubTitleParserClass()
{
}


/******************************************************************************
*
* NAME
*     SubTitleParserClass::GetSubTitles
*
* DESCRIPTION
*
* INPUTS
*     NONE
*
* RESULTS
*
******************************************************************************/

DynamicVectorClass<SubTitleClass*>* SubTitleParserClass::Get_Sub_Titles(const char* moviename)
{
	DynamicVectorClass<SubTitleClass*>* subTitleCollection = nullptr;

	// Find the movie marker
	if (Find_Movie_Entry(moviename) == true)	{
		// Allocate container to hold subtitles
		subTitleCollection = new DynamicVectorClass<SubTitleClass*>;
		WWASSERT(subTitleCollection != nullptr);

		if (subTitleCollection != nullptr) {
			for (;;) {
				// Retrieve a line from the control file
				unichar_t* string = Get_Next_Line();

				if ((string != nullptr) && (u_strlen(string) > 0)) {
					// Check for subtitle entry markers
					if ((string[0] == U_CHAR('<')) && (string[u_strlen(string) - 1] == U_CHAR('>'))) {
						// Trim off markers
						string++;
						string[u_strlen(string) - 1] = 0;
						u_strtrim(string);

						// Ignore empty caption
						if (u_strlen(string) == 0) {
							continue;
						}

						// Create a new SubTitleClass
						SubTitleClass* subTitle = new SubTitleClass();
						WWASSERT(subTitle != nullptr);

						if (subTitle == nullptr) {
							WWDEBUG_SAY(("***** Failed to create SubTitleClass!\n"));
							break;
						}

						if (Parse_Sub_Title(string, subTitle) == true)	{
							subTitleCollection->Add(subTitle);
						}
						else {
							delete subTitle;
						}

						continue;
					}

					// Terminate if end movie token encountered.
					if (u_strncasecmp(string, ENDMOVIE_TOKEN, u_strlen(ENDMOVIE_TOKEN), U_COMPARE_CODE_POINT_ORDER) == 0) {
						break;
					}
				}
			}

			if (subTitleCollection->Count() == 0) {
				delete subTitleCollection;
				subTitleCollection = nullptr;
			}
		}
	}

	return subTitleCollection;
}


/******************************************************************************
*
* NAME
*     SubTitleParserClass::FindMovieEntry
*
* DESCRIPTION
*     No description provided,
*
* INPUTS
*     Moviename - Pointer to name of movie to find subtitles for.
*
* RESULTS
*     Success - True if movie entry found; False if unable to find movie entry.
*
******************************************************************************/

bool SubTitleParserClass::Find_Movie_Entry(const char* moviename)
{
	// Convert the moviename into Unicode
	WWASSERT(moviename != nullptr);
	unichar_t wideName[32];
	u_mbtows(wideName, moviename, 32);

	do {
		// Retrieve line of text
		unichar_t* string = Get_Next_Line();

		// Terminate if no string read.
		if (string == nullptr) {
			break;
		}

		// Look for begin movie token
		if (u_strncasecmp(string, BEGINMOVIE_TOKEN, u_strlen(BEGINMOVIE_TOKEN), U_COMPARE_CODE_POINT_ORDER) == 0) {
			// Get moviename following the token
			unichar_t* ptr = u_strchr(string, U_CHAR(' '));

			// Check for matching moviename
			if (ptr != nullptr) {
				u_strtrim(ptr);

				if (u_strcasecmp(ptr, wideName, U_COMPARE_CODE_POINT_ORDER) == 0) {
					WWDEBUG_SAY(("Found movie entry %s\n", moviename));
					return true;
				}
			}
		}
	} while (true);

	return false;
}


/******************************************************************************
*
* NAME
*     SubTitleParserClass::ParseSubTitle
*
* DESCRIPTION
*
* INPUTS
*     unichar_t* string
*     SubTitleClass* subTitle
*
* RESULTS
*     bool
*
******************************************************************************/

bool SubTitleParserClass::Parse_Sub_Title(unichar_t* string, SubTitleClass* subTitle)
{
	// OpenW3D @fix cfehunter 07/03/2025
	// Empty char to assign an empty string to the mutable pointer
	unichar_t empty = U_CHAR('\0');

	// Parameter check
	WWASSERT(string != nullptr);
	WWASSERT(subTitle != nullptr);

	for (;;) {
		// Find token separator
		unichar_t* separator = u_strchr(string, U_CHAR('='));

		if (separator == nullptr) {
			WWDEBUG_SAY(("Error on line %d: syntax error\n", Get_Line_Number()));
			return false;
		}

		// nullptr terminate token part
		*separator++ = 0;

		// Tokens are to the left of the separator
		unichar_t* token = string;
		u_strtrim(token);

		// Parameters are to the right of the separator
		unichar_t* param = separator;
		u_strtrim(param);

		// Quoted parameters are treated as literals (ignore contents)
		if (param[0] == U_CHAR('"')) {
			// Skip leading quote
			param++;

			// Use next quote to mark end of parameter
			separator = u_strchr(param, U_CHAR('"'));

			if (separator == nullptr) {
				WWDEBUG_SAY(("Error on line %d: mismatched quotes\n", Get_Line_Number()));
				return false;
			}

			// nullptr terminate parameter
			*separator++ = 0;

			// Skip any comma following a literal string since we used the trailing
			// quote to terminate the tokens parameters
			u_strtrim(separator);

			if (*separator == U_CHAR(',')) {
				separator++;
			}

			// Advance string past quoted parameter
			string = separator;
		}
		else {
			// Look for separator to next token
			separator = u_strpbrk(param, U_CHAR(", "));

			if (separator != nullptr) {
				*separator++ = 0;
				string = separator;
			}
			else {
				string = &empty;
			}
		}

		// Error on empty tokens
		if (u_strlen(token) == 0) {
			WWDEBUG_SAY(("Error on line %d: missing token\n", Get_Line_Number()));
			return false;
		}

		// Parse current token
		Parse_Token(token, param, subTitle);

		// Prepare for next token
		u_strtrim(string);

		if (u_strlen(string) == 0) {
			break;
		}
	}

	return true;
}


/******************************************************************************
*
* NAME
*     SubTitleParserClass::ParseToken
*
* DESCRIPTION
*
* INPUTS
*     unichar_t* token
*     unichar_t* param
*     SubTitleClass* subTitle
*
* RESULTS
*     NONE
*
******************************************************************************/

void SubTitleParserClass::Parse_Token(unichar_t* token, unichar_t* param, SubTitleClass* subTitle)
{
	// Parameter check
	WWASSERT(token != nullptr);
	WWASSERT(subTitle != nullptr);

	if (token != nullptr) {
		int index = 0;

		while (mTokenHooks[index].Token != nullptr) {
			TokenHook& hook = mTokenHooks[index];

			if (u_strcasecmp(hook.Token, token, U_COMPARE_CODE_POINT_ORDER) == 0) {
				WWASSERT(subTitle != nullptr);
				hook.Handler(param, subTitle);
				return;
			}

			index++;
		}
	}
}


/******************************************************************************
*
* NAME
*     SubTitleParserClass::GetNextLine
*
* DESCRIPTION
*     Retrieve the next line of text from the control file.
*
* INPUTS
*     NONE
*
* RESULTS
*     String - Pointer to next line of text. nullptr if error or EOF.
*
******************************************************************************/

unichar_t* SubTitleParserClass::Get_Next_Line(void)
{
	bool eof = false;

	while (eof == false) {
		// Read in a line of text
		Read_Line(mInput, mBuffer, MAXIMUM_LINE_LENGTH, eof);
		mLineNumber++;

		// Remove whitespace
		unichar_t* string = u_strtrim(mBuffer);

		// Skip comments and blank lines
		if ((u_strlen(string) > 0) && (string[0] != U_CHAR(';'))) {
			return string;
		}
	}

	return nullptr;
}


// Convert a time string in the format hh:mm:ss:tt into 1/60 second ticks.
unsigned int Decode_Time_String(unichar_t* string)
{
	#define TICKS_PER_SECOND 60
	#define TICKS_PER_MINUTE (60 * TICKS_PER_SECOND)
	#define TICKS_PER_HOUR   (60 * TICKS_PER_MINUTE)

	WWASSERT(string != nullptr);

	unsigned hours = 0, minutes = 0, seconds = 0, hundredth = 0;
	u_sscanf_u(string, U_CHAR("%u:%u:%u:%u"), &hours, &minutes, &seconds, &hundredth);

	unsigned int time = (hours * TICKS_PER_HOUR);
	time += (minutes * TICKS_PER_MINUTE);
	time += (seconds * TICKS_PER_SECOND);
	time += ((hundredth * TICKS_PER_SECOND) / 100);

	return time;
}


void Parse_Time(unichar_t* param, SubTitleClass* subTitle)
{
	WWASSERT(param != nullptr);
	WWASSERT(subTitle != nullptr);
	unsigned int time = Decode_Time_String(param);
	subTitle->Set_Display_Time(time);
}


void Parse_Duration(unichar_t* param, SubTitleClass* subTitle)
{
	WWASSERT(param != nullptr);
	WWASSERT(subTitle != nullptr);
	unsigned int time = Decode_Time_String(param);

	if (time > 0) {
		subTitle->Set_Display_Duration(time);
	}
}


void Parse_Position(unichar_t* param, SubTitleClass* subTitle)
{
	static struct
	{
		const unichar_t* Name;
		SubTitleClass::Alignment Align;
		} _alignLookup[] = {
			{U_CHAR("Left"), SubTitleClass::Left},
			{U_CHAR("Right"), SubTitleClass::Right},
			{U_CHAR("Center"), SubTitleClass::Center},
			{nullptr, SubTitleClass::Center}
	};

	WWASSERT(subTitle != nullptr);
	WWASSERT(param != nullptr);

	unichar_t* ptr = param;

	// Line position
	unichar_t* separator = u_strchr(ptr, U_CHAR(':'));

	if (separator != nullptr) {
		*separator++ = 0;
		int linePos = 0;
		u_sscanf_u(ptr, U_CHAR("%d"), &linePos);
		subTitle->Set_Line_Position(linePos);
		ptr = separator;
	}

	// Justification
	SubTitleClass::Alignment align = SubTitleClass::Center;
	int index = 0;

	while (_alignLookup[index].Name != nullptr) {
		if (u_strcasecmp(ptr, _alignLookup[index].Name, U_COMPARE_CODE_POINT_ORDER) == 0) {
			align = _alignLookup[index].Align;
			break;
		}

		index++;
	}

	subTitle->Set_Alignment(align);
}


void Parse_Color(unichar_t* param, SubTitleClass* subTitle)
{
	WWASSERT(param != nullptr);
	WWASSERT(subTitle != nullptr);

	unsigned char red = 0, green = 0, blue = 0;
	u_sscanf_u(param, U_CHAR("%hhu:%hhu:%hhu"), &red, &green, &blue);
	subTitle->Set_RGB_Color(red, green, blue);

}


void Parse_Text(unichar_t* param, SubTitleClass* subTitle)
{
	WWASSERT(param != nullptr);
	WWASSERT(subTitle != nullptr);

	subTitle->Set_Caption(param);
}
