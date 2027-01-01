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

/******************************************************************************
*
* NAME
*     $Archive: /Commando/Code/Commando/DlgWebPage.cpp $
*
* DESCRIPTION
*     Web Browser dialog
*
* PROGRAMMER
*     Denzil E. Long, Jr.
*     $Author: Denzil_l $
*
* VERSION INFO
*     $Revision: 9 $
*     $Modtime: 10/30/01 10:08p $
*
******************************************************************************/

#include "DlgWebPage.h"
#include "renegadedialog.h"
#include "WebBrowser.h"
#include <wwui/popupdialog.h>
#include <wwui/dialogcontrol.h>
#include <Combat/directinput.h>
#include <ww3d2/ww3d.h>
#include "DlgMessageBox.h"
#include <Combat/string_ids.h>
#include "wwdebug.h"


/******************************************************************************
*
* NAME
*     DlgWebPage::DoDialog
*
* DESCRIPTION
*     Show the specified web page.
*
* INPUTS
*     Page - Page to display.
*
* RESULT
*     NONE
*
******************************************************************************/

void DlgWebPage::DoDialog(const char* page)
	{
	WWASSERT_PRINT(page && (strlen(page) > 0), "Invalid parameter.\n");

	if ((page == nullptr) || (strlen(page) == 0))
		{
		return;
		}

	DlgWebPage* dialog = new DlgWebPage;

	if (dialog)
		{
		bool success = dialog->FinalizeCreate();

		if (success)
			{
#if WEBBROWSER_ENABLED
			// If we are using the embedded browser then show the webpage. Otherwise
			// ask the user if they want to launch an external browser to view the page.
			if (dialog->mBrowser->UsingEmbeddedBrowser())
				{
				dialog->Start_Dialog();
				dialog->mBrowser->ShowWebPage(page);
				}
			else
#endif // WEBBROWSER_ENABLED
				{
				// Increment the dialog reference so the dialog will be around for the
				// message box result.
				dialog->Add_Ref();

				dialog->mPage = page;
				DlgMsgBox::DoDialog(0, IDS_WEB_LAUNCHBROWSER,
						DlgMsgBox::YesNo, static_cast< Observer<DlgMsgBoxEvent>* >(dialog));
				}
			}

		// The dialog manager keeps a referenece to the dialog.
		dialog->Release_Ref();
		}
	}


/******************************************************************************
*
* NAME
*     DlgWebPage::DlgWebPage
*
* DESCRIPTION
*     Default constructor
*
* INPUTS
*     NONE
*
* RESULT
*     NONE
*
******************************************************************************/

DlgWebPage::DlgWebPage() :
		DialogBaseClass(GetRenegadeDialog(RenegadeDialogID::IDD_WEBPAGE))
	{
	WWDEBUG_SAY(("Instantiating DlgWebPage\n"));
	}


/******************************************************************************
*
* NAME
*     DlgWebPage::~DlgWebPage
*
* DESCRIPTION
*     Destructor
*
* INPUTS
*     NONE
*
* RESULT
*     NONE
*
******************************************************************************/

DlgWebPage::~DlgWebPage()
	{
	WWDEBUG_SAY(("Destroying DlgWebPage\n"));

#if WEBROWSER_ENABLED
	if (mBrowser)
		{
		mBrowser->Release();
		}
#endif
	}


/******************************************************************************
*
* NAME
*     DlgWebPage::FinalizeCreate
*
* DESCRIPTION
*     Finalize object creation. (Initialize object)
*
* INPUTS
*     NONE
*
* RESULT
*     Success - True if successful; False if failed.
*
******************************************************************************/

bool DlgWebPage::FinalizeCreate(void)
	{
#if WEBBROWSER_ENABLED
	mBrowser = WebBrowser::CreateInstance(MainWindow);

	if (mBrowser)
		{
		Observer<WebEvent>::NotifyMe(*mBrowser);
		return true;
		}
#endif
	return false;
	}


/******************************************************************************
*
* NAME
*     DlgWebPage::Start_Dialog
*
* DESCRIPTION
*
* INPUTS
*     NONE
*
* RESULT
*     NONE
*
******************************************************************************/

void DlgWebPage::Start_Dialog(void)
	{
	DirectInput::Unacquire();
	WW3D::Flip_To_Primary();
	DialogBaseClass::Start_Dialog();
	}


/******************************************************************************
*
* NAME
*     DlgWebPage::End_Dialog
*
* DESCRIPTION
*
* INPUTS
*     NONE
*
* RESULT
*     NONE
*
******************************************************************************/

void DlgWebPage::End_Dialog(void)
	{
	DirectInput::Acquire();
	DialogBaseClass::End_Dialog();
	SetFocus(MainWindow);
	}


/******************************************************************************
*
* NAME
*     DlgWebPage::On_Frame_Update
*
* DESCRIPTION
*
* INPUTS
*     NONE
*
* RESULT
*     NONE
*
******************************************************************************/

void DlgWebPage::On_Frame_Update(void)
	{
	DialogBaseClass::On_Frame_Update();

#if WEBBROWSER_ENABLED
	if (mBrowser)
		{
		bool usingEmbedded = mBrowser->UsingEmbeddedBrowser();

		if (!usingEmbedded)
			{
			bool externalRunning = mBrowser->IsExternalBrowserRunning();
			bool gameActivated = (GameInFocus || (GetTopWindow(nullptr) == MainWindow)
					|| (GetForegroundWindow() == MainWindow));

			if (!externalRunning || gameActivated)
				{
				WWDEBUG_SAY(("***** Reactivating Game *****\n"));

				HWND topWindow = GetTopWindow(nullptr);

        if (topWindow != MainWindow)
					{
          SetForegroundWindow(MainWindow);
          ShowWindow(MainWindow, SW_RESTORE);
					}

				End_Dialog();
				}
			}
		}
#endif
	}


/******************************************************************************
*
* NAME
*     DlgWebPage::HandleNotification(WebEvent)
*
* DESCRIPTION
*     Handle web event notifications
*
* INPUTS
*     WebEvent - WebEvent to handle
*
* RESULT
*     NONE
*
******************************************************************************/

void DlgWebPage::HandleNotification(WebEvent& event)
	{
#if WEBBROWSER_ENABLED
	switch (event.Event())
		{
		case WebEvent::Quit:
			End_Dialog();
			break;

		case WebEvent::CertificationFailed:
			{
			WebBrowser* browser = event.Subject();
			browser->Hide();

			DlgMsgBox::DoDialog(IDS_WEB_ERROR, IDS_WEB_PAGEFAILED);

			End_Dialog();
			}
			break;

		default:
			break;
		}
#endif
	}


/******************************************************************************
*
* NAME
*     DlgWebPage::HandleNotification(DlgMsgBoxEvent)
*
* DESCRIPTION
*     Handle message box dialog event notifications
*
* INPUTS
*     DlgMsgBoxEvent - Message box event to handle.
*
* RESULT
*     NONE
*
******************************************************************************/

void DlgWebPage::HandleNotification(DlgMsgBoxEvent& event)
	{
	switch (event.Event())
		{
		case DlgMsgBoxEvent::Yes:
			// Start the dialog to monitor the external browser.
			Start_Dialog();
#if WEBBROWSER_ENABLED
			mBrowser->ShowWebPage(mPage);
#else
			WWDEBUG_ERROR(("Not implemented"));
#endif

			// Release the reference we added to keep the dialog alive until this point.
			Release_Ref();
			break;

		case DlgMsgBoxEvent::No:
			// Release the reference we added to keep the dialog alive until this point.
			Release_Ref();
			break;

		default:
			break;
		}
	}

