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

// WWConfig.cpp : Defines the class behaviors for the application.
//

#include "StdAfx.h"
#include "WWConfig.h"
#include "WWConfigDlg.h"
#include "ffactory.h"
#include "argv.h"
#include "locale_api.h"
#include "openw3d.h"
#include "wwconfig_ids.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

int GlobalExitValue=1;
void AutoConfigSettings();
void CheckDriverVersion();


/////////////////////////////////////////////////////////////////////////////
// CWWConfigApp

BEGIN_MESSAGE_MAP(CWWConfigApp, CWinApp)
	//{{AFX_MSG_MAP(CWWConfigApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CWWConfigApp construction

CWWConfigApp::CWWConfigApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CWWConfigApp object

CWWConfigApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CWWConfigApp initialization
//	Modified: 12/06/2001 by	MML	- Retrieving strings from Locomoto file.

BOOL CWWConfigApp::InitInstance()
{
	AfxEnableControlContainer();

	//-------------------------------------------------------------------------
	//	Standard initialization
	//
	//	If you are not using these features and wish to reduce the size
	//	of your final executable, you should remove from the following
	//	the specific initialization routines you do not need.
	//-------------------------------------------------------------------------

	//-------------------------------------------------------------------------
	// Get the Command line parameters.
	//-------------------------------------------------------------------------
	const char *cmd = m_lpCmdLine != nullptr ? m_lpCmdLine : "";

	if (!OpenW3D::Set_Config_File_Path_From_Command_Line(cmd)) {
		::MessageBoxA(nullptr, "Missing value for --ini.", "WWConfig", MB_ICONERROR | MB_OK);
		return false;
	}

	// Resolve the config file path before later arguments can change the working directory.
	OpenW3D::Get_Config_File_Path();

	//=========================================================================
	// Init the strings.
	//=========================================================================
	int language = -1;

	if (OpenW3D::Command_Line_Has_Arg(cmd, "-French")) {
		language = 	IDL_FRENCH;
	} else if (OpenW3D::Command_Line_Has_Arg(cmd, "-German")) {
		language = 	IDL_GERMAN;
	} else if (OpenW3D::Command_Line_Has_Arg(cmd, "-Japanese")) {
		language = 	IDL_JAPANESE;
	} else if (OpenW3D::Command_Line_Has_Arg(cmd, "-Korean")) {
		language = 	IDL_KOREAN;
	} else if (OpenW3D::Command_Line_Has_Arg(cmd, "-Chinese")) {
		language = 	IDL_CHINESE;
	} else if (OpenW3D::Command_Line_Has_Arg(cmd, "-English")) {
		language = 	IDL_ENGLISH;
	}

	Locale_Init( language, "WWConfig.loc" );

	SimpleFileFactoryClass *ff = dynamic_cast<SimpleFileFactoryClass *>(_TheWritingFileFactory);
	ff->Append_Sub_Directory("DATA/");
	ff = dynamic_cast<SimpleFileFactoryClass *>(_TheFileFactory);
	ff->Append_Sub_Directory("DATA/");

	//
	//
	//
	if (OpenW3D::Command_Line_Has_Arg(cmd, "-autoconfig")) {
		AutoConfigSettings();
	}
	else if (OpenW3D::Command_Line_Has_Arg(cmd, "-driverversion")) {
		CheckDriverVersion();
	}
	else {
		CWWConfigDlg dlg;
		m_pMainWnd = &dlg;
		INT_PTR nResponse = dlg.DoModal();
		if (nResponse == IDOK)
		{
			// TODO: Place code here to handle when the dialog is
			//  dismissed with OK
		}
		else if (nResponse == IDCANCEL)
		{
			// TODO: Place code here to handle when the dialog is
			//  dismissed with Cancel
		}
	}

	//-------------------------------------------------------------------------
	// Free the strings.
	//-------------------------------------------------------------------------
	Locale_Restore();

	// Since the dialog has been closed, return false so that we exit the
	//  application, rather than start the application's message pump.
	return false;
}

int CWWConfigApp::ExitInstance()
{
	// TODO: Add your specialized code here and/or call the base class

	CWinApp::ExitInstance();
	return GlobalExitValue;
}
