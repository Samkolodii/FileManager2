#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/dir.h>
#include <wx/filename.h>
#include <wx/mimetype.h>
#include <wx/menu.h>


//Creating the Frame for our file manager
class FileManagerFrame : public wxFrame
{
public:
    //public class
    FileManagerFrame();

private:
    //creating pointers and variables
    wxListCtrl* m_fileList;
    wxTextCtrl* m_pathText;
    wxString m_currentPath;
    wxString m_clipBoardPath;
    wxStatusBar* m_statusBar;
    bool m_isCut;
    long m_selectedIndex;

    //creating functions
    void OnItemRightClick(wxListEvent& event);
    void OnOpenFile(wxCommandEvent& event);
    void OnRenameFile(wxCommandEvent& event);
    void OnDeleteFile(wxCommandEvent& event);
    void OnItemActivated(wxListEvent& event);
    void LoadDirectory(const wxString& path);
    void OpenFile(const wxString& filepath);
    void OpenPrevPath (const wxCommandEvent& filepath);
    void CreateNewDir(const wxCommandEvent& filepath);
    void ReloadFile(const wxCommandEvent& filepath);
    void Cut(const wxCommandEvent& filepath);
    void Copy(const wxCommandEvent& filepath);
    void Paste(const wxCommandEvent& filepath);
    bool CopyDirectory(const wxString& filepath, const wxString& destpath);
    void CreateMenuBar();
    void Exit(wxCommandEvent& event);

    //declaring that this frame will use an event table so the wx could rotate around the GUI events
    wxDECLARE_EVENT_TABLE();
};

//Creating all the ID's for all the action that FileManager will perform
enum {
    ID_OPEN = wxID_HIGHEST + 1, ID_RENAME, ID_DELETE, ID_CREATE_DIR, ID_RELOAD, ID_CUT, ID_COPY, ID_PASTE, ID_EXIT
};

//Event Handler
wxBEGIN_EVENT_TABLE(FileManagerFrame, wxFrame)
//when the close trigger gets used it leaves the program
wxEND_EVENT_TABLE()

//Adding everything to a frame
FileManagerFrame::FileManagerFrame()
    //Creating a fast class for the Frame with null ptr, doesn't matter what ID, title, spawns at a Default position with a
    //given size
    : wxFrame(nullptr, wxID_ANY, "Simple File Manager",
              wxDefaultPosition, wxSize(1000, 800)), m_clipBoardPath(""), m_isCut(false){

    //creting Menu Bar for the properties of the file manager
    CreateMenuBar();

    // Creating a main panel
    wxPanel* panel = new wxPanel(this);
    //Our files will be listed vertically so the box sizer will be vertical
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

    // Creating a tool bar for needed buttons
    wxBoxSizer* toolbarSizer = new wxBoxSizer(wxHORIZONTAL);
    wxBoxSizer* toolbarSizer2 = new wxBoxSizer(wxHORIZONTAL);

    //button that will take us to a previous directory
    wxButton* prev = new wxButton(panel, wxID_ANY, "Prev");
    prev->Bind(wxEVT_BUTTON, &FileManagerFrame::OpenPrevPath, this);

    //creating a new directory button that will create a new directory
    wxButton* newDirBtn = new wxButton(panel , ID_CREATE_DIR, "New Folder");
    newDirBtn -> Bind(wxEVT_BUTTON, &FileManagerFrame::CreateNewDir, this);

    //creating a button that will reload a current directory is there are new files installed
    wxButton* reload = new wxButton(panel , ID_RELOAD, "Refresh");
    reload -> Bind(wxEVT_BUTTON, &FileManagerFrame::ReloadFile, this);


    //creating a text input field that stores a pointer in m_pathText and assign it to the parent class panel, automatic id
    m_pathText = new wxTextCtrl(panel, wxID_ANY, "",
                                wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
    m_pathText ->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) {
        LoadDirectory(m_pathText->GetValue());
    });

    //adding the textBox to the toolbar
    toolbarSizer->Add(m_pathText, 4, wxALL | wxEXPAND, 5);

    //adding the buttons to a different toolbar
    toolbarSizer2->Add(prev, 1, wxALL, 5);
    toolbarSizer2->Add(newDirBtn, 1, wxALL, 5);
    toolbarSizer2->Add(reload,1,wxALL, 5);
    // toolbarSizer2->Add

    //adding a tool bars to the main to be the whole and we will be able to perform operations
    mainSizer->Add(toolbarSizer2, 0, wxEXPAND);
    mainSizer->Add(toolbarSizer, 0, wxEXPAND);

    // creating a file listing part in which in a parent frame, with auto generated ID, default position, default size,
    m_fileList = new wxListCtrl(panel, wxID_ANY, wxDefaultPosition,
                                wxDefaultSize,
                                wxLC_REPORT | wxLC_SINGLE_SEL);

    //subdividing the file list to list the name, size and type separately
    m_fileList->AppendColumn("Name", wxLIST_FORMAT_LEFT, 400);
    m_fileList->AppendColumn("Type", wxLIST_FORMAT_LEFT, 150);
    m_fileList->AppendColumn("Size", wxLIST_FORMAT_RIGHT, 150);
    m_fileList ->AppendColumn("Date", wxLIST_FORMAT_RIGHT, 300);

    //Opening a file when clicked on it
    m_fileList->Bind(wxEVT_LIST_ITEM_ACTIVATED, &FileManagerFrame::OnItemActivated, this);

    //adding the filelist to the main
    mainSizer->Add(m_fileList, 1, wxALL | wxEXPAND, 5);
    //adding everything to the main panel
    panel->SetSizer(mainSizer);

    // Load home directory
    m_currentPath = wxGetHomeDir();
    LoadDirectory(m_currentPath);

    //Creates a status bar
    m_statusBar = CreateStatusBar();
    m_statusBar->SetStatusText("Ready");


    //creating entries with which we could use keyboard shortcuts for perform features
    wxAcceleratorEntry entries [9];

    entries[0].Set(wxACCEL_CTRL, (int) 'C', ID_COPY);
    entries[1].Set(wxACCEL_CTRL, (int) 'X', ID_CUT);
    entries[2].Set(wxACCEL_CTRL, (int) 'V', ID_PASTE);
    entries[3].Set(wxEVT_LIST_ITEM_ACTIVATED, WXK_RETURN, ID_OPEN);
    entries[4].Set(wxACCEL_CTRL, 'N', ID_CREATE_DIR);
    entries[5].Set(wxACCEL_NORMAL, WXK_F2, ID_RENAME);
    entries[6].Set(wxACCEL_NORMAL, WXK_DELETE, ID_DELETE);
    entries[7].Set(wxACCEL_NORMAL, WXK_F5, ID_RELOAD);
    entries[8].Set(wxACCEL_CTRL, 'Q', ID_EXIT);


    //creating a table with entries that will be in the menu and perform the methods linked to the shortcuts
    wxAcceleratorTable accel(9, entries);
    SetAcceleratorTable(accel);

    Bind(wxEVT_MENU, &FileManagerFrame::Copy, this, ID_COPY);
    Bind(wxEVT_MENU, &FileManagerFrame::Cut, this, ID_CUT);
    Bind(wxEVT_MENU, &FileManagerFrame::Paste, this, ID_PASTE);
    Bind(wxEVT_MENU, &FileManagerFrame::CreateNewDir, this, ID_CREATE_DIR);
    Bind(wxEVT_MENU, &FileManagerFrame::OnRenameFile, this, ID_RENAME);
    Bind(wxEVT_MENU, &FileManagerFrame::OnDeleteFile, this, ID_DELETE);
    Bind(wxEVT_MENU, &FileManagerFrame::ReloadFile, this, ID_RELOAD);
    Bind(wxEVT_MENU, & FileManagerFrame::Exit, this,ID_EXIT);


    //inputing the current home directory when we open the file manager
    m_currentPath = wxGetHomeDir();
    LoadDirectory(m_currentPath);

    //centers parent window in the center
    Centre();
}


//when we click on the file we can enter it
void FileManagerFrame::OnItemActivated(wxListEvent& event)
{
    long index = event.GetIndex();
    wxString name = m_fileList->GetItemText(index);
    wxString type = m_fileList->GetItemText(index, 1);

    //opening directory
    if (type == "Directory")
    {
        wxString newPath = m_currentPath;
        if (!newPath.EndsWith(wxFileName::GetPathSeparator()))
            newPath += wxFileName::GetPathSeparator();
        newPath += name;

        LoadDirectory(newPath);
        //opening a file in the system.
    }else if (type == "File")
    {
        wxString fullPath = m_currentPath;
        if (!fullPath.EndsWith(wxFileName::GetPathSeparator()))
            fullPath += wxFileName::GetPathSeparator();
        fullPath += name;

        OpenFile(fullPath);
    }
}

//loading the current directory in the given path
void FileManagerFrame::LoadDirectory(const wxString& path)
{
    m_fileList->DeleteAllItems();
    m_currentPath = path;
    m_pathText->SetValue(path);

    wxDir dir(path);
    if (!dir.IsOpened())
    {
        wxMessageBox("Cannot open directory: " + path, "Error",
                     wxOK | wxICON_ERROR);
        return;
    }

    wxString filename;

    // List directories first
    bool cont = dir.GetFirst(&filename, "", wxDIR_DIRS);
    while (cont)
    {
        long index = m_fileList->InsertItem(m_fileList->GetItemCount(),
                                            filename);
        m_fileList->SetItem(index, 1, "Directory");
        m_fileList->SetItem(index, 2, "");
        wxFileName dirFn(path, filename);
        wxDateTime modTime = dirFn.GetModificationTime();
        m_fileList->SetItem(index, 3, modTime.IsValid() ? modTime.FormatISOCombined(' ') : "");

        cont = dir.GetNext(&filename);
    }

    // List files
    cont = dir.GetFirst(&filename, "", wxDIR_FILES);
    while (cont)
    {
        long index = m_fileList->InsertItem(m_fileList->GetItemCount(),
                                            filename);
        m_fileList->SetItem(index, 1, "File");

        // Get file size
        wxFileName fn(path, filename);
        wxULongLong size = fn.GetSize();
        if (size != wxInvalidSize)
        {
            wxString sizeStr;
            if (size > 1024 * 1024)
                sizeStr.Printf("%.2f MB", size.ToDouble() / (1024.0 * 1024.0));
            else if (size > 1024)
                sizeStr.Printf("%.2f KB", size.ToDouble() / 1024.0);
            else
                sizeStr.Printf("%llu B", size.GetValue());

            m_fileList->SetItem(index, 2, sizeStr);
        }

        wxDateTime modTime = fn.GetModificationTime();
        m_fileList->SetItem(index, 3, modTime.IsValid() ? modTime.FormatISOCombined(' ') : "");

        cont = dir.GetNext(&filename);
    }
}
    //function that will help us open files
void FileManagerFrame::OpenFile(const wxString& filepath) {
    wxFileName fn(filepath);

    //handling an error
    if (!fn.FileExists())
    {
        wxMessageBox("File does not exist: " + filepath, "Error",
                     wxOK | wxICON_ERROR);
        return;
    }

    //opening a file in their own format using OS's default application
    wxFileType* fileType = wxTheMimeTypesManager->GetFileTypeFromExtension(fn.GetExt());

    //handling opening a file
    if (fileType)
    {
        wxString command = fileType->GetOpenCommand(filepath);
        delete fileType;


        if (!command.IsEmpty())
        {
            wxExecute(command);
        }
        else
        {
            if (!wxLaunchDefaultApplication(filepath))
            {
                wxMessageBox("Could not open file: " + filepath, "Error",
                             wxOK | wxICON_ERROR);
            }
        }
    }
    else
    {
        if (!wxLaunchDefaultApplication(filepath))
        {
            wxMessageBox("Could not open file: " + filepath +
                        "\nNo default application found for this file type.",
                        "Error", wxOK | wxICON_ERROR);
        }
    }
}

//functio that will add a menu on the right click on the file is we were to edit it
void FileManagerFrame::OnItemRightClick(wxListEvent &event) {
    m_selectedIndex = event.GetIndex();
    wxString type = m_fileList->GetItemText(m_selectedIndex, 1);

    if (type == "File") {
        wxMenu menu;
        menu.Append(ID_OPEN, "Open");
        menu.Append(ID_RENAME, "Rename");
        menu.Append(ID_DELETE, "Delete");

        menu.Bind(wxEVT_MENU, &FileManagerFrame:: OnOpenFile, this , ID_OPEN);
        menu.Bind(wxEVT_MENU, &FileManagerFrame:: OnRenameFile, this , ID_RENAME);
        menu.Bind(wxEVT_MENU, &FileManagerFrame:: OnDeleteFile, this , ID_DELETE);

        PopupMenu(&menu);
    }
}

//handling the file opening function
void FileManagerFrame::OnOpenFile(wxCommandEvent &event) {
    wxString name = m_fileList->GetItemText(m_selectedIndex);
    wxString fullPath = m_currentPath;

    if (!fullPath.EndsWith(wxFileName::GetPathSeparator())) {
        fullPath += wxFileName::GetPathSeparator();
    }
    fullPath += name;

    OpenFile(fullPath);
}

//handling the renaming of the file function
void FileManagerFrame::OnRenameFile(wxCommandEvent &event) {

    wxString oldName = m_fileList->GetItemText(m_selectedIndex);

    wxTextEntryDialog dialog(this, "Enter new name: ", "Rename File", oldName);

    if (dialog.ShowModal() == wxID_OK) {
        wxString newName = dialog.GetValue();

        if (newName.IsEmpty() || newName == oldName) return ;

        wxString oldPath = m_currentPath;
        if (!oldPath.EndsWith(wxFileName::GetPathSeparator())) oldPath += wxFileName::GetPathSeparator();
        oldPath += oldName;


        wxString newPath = m_currentPath;
        if (!newPath.EndsWith(wxFileName::GetPathSeparator())) newPath += wxFileName::GetPathSeparator();
        newPath +=newName;

        if (wxFileExists(newPath)) {
            wxMessageBox("A file name already exists!", "Error", wxOK | wxICON_ERROR);
        }

        if (wxRenameFile(oldPath, newPath)) {
            LoadDirectory(m_currentPath);
        }
        else {
            wxMessageBox("Failed to rename a file!", "Error", wxOK | wxICON_ERROR);
        }
    }

}

//handling the deletion of a file function
void FileManagerFrame::OnDeleteFile(wxCommandEvent &event) {

    wxString name = m_fileList->GetItemText(m_selectedIndex);

    int result = wxMessageBox("Are you sure you want to delete " + name + "?",
        "Confirm Delete",wxYES_NO | wxICON_QUESTION);

    if (result == wxYES) {
        wxString fullPath = m_currentPath;
        if (!fullPath.EndsWith(wxFileName::GetPathSeparator()))
            fullPath += wxFileName::GetPathSeparator();
        fullPath += name;


        if (wxRemoveFile(fullPath)) {
            LoadDirectory(m_currentPath);
        }else {
            wxMessageBox ("Failed to delete file", "Error", wxOK | wxICON_ERROR);
        }
    }
}


//handling the opening of the previous path into the directory function
void FileManagerFrame::OpenPrevPath(const wxCommandEvent &filepath) {
    wxFileName fn(m_currentPath);
    fn.AssignDir(m_currentPath);

    if (fn.GetDirCount() > 0)
    {
        fn.RemoveLastDir();
        wxString parentPath = fn.GetPath();

        if (parentPath.IsEmpty())
            parentPath = wxFileName::GetPathSeparator();

        LoadDirectory(parentPath);
    }
}

//handling the creation of a new directory function
void FileManagerFrame::CreateNewDir(const wxCommandEvent &filepath) {

    wxTextEntryDialog dialog(this, "Enter directory name: ", "Create new directory");

    if (dialog.ShowModal() == wxID_OK) {
        wxString dirName = dialog.GetValue();

        if (dirName.IsEmpty()) {
            wxMessageBox("Directory name cannot be empty !", "Error", wxOK | wxICON_ERROR);
            return;
        }

        wxString newDirPath = m_currentPath;

        if (!newDirPath.EndsWith(wxFileName:: GetPathSeparator())) newDirPath += wxFileName::GetPathSeparator();

        newDirPath += dirName;

        if (wxFileName::DirExists(newDirPath)) {
            wxMessageBox("The current file already exists in the corectory!", "Error", wxOK | wxICON_ERROR);
            return;
        }

        if (wxFileName::Mkdir(newDirPath)) {
            LoadDirectory(m_currentPath);
        }else {
            wxMessageBox("Failed to create new directory", "Error", wxOK | wxICON_ERROR);
        }
    }
}

//handling the reloading of the current directory function
void FileManagerFrame::ReloadFile(const wxCommandEvent &filepath) {
    LoadDirectory(m_currentPath);
}

//handling the copy of the selected file/direction function
void FileManagerFrame::Copy(const wxCommandEvent &filepath) {
    long selected = m_fileList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);

    if (selected == -1) {
        wxMessageBox("Please select a file or directory to copy!", "Error", wxOK | wxICON_ERROR);
        return;
    }

    wxString name = m_fileList ->GetItemText(selected);
    m_clipBoardPath = m_currentPath;
    if (!m_clipBoardPath.EndsWith(wxFileName::GetPathSeparator()))
        m_clipBoardPath += wxFileName::GetPathSeparator();
    m_clipBoardPath += name;

    m_isCut = false;
    m_statusBar ->SetStatusText("Copied "+ name);
}

//handling the cut of the selected file/direction function
void FileManagerFrame::Cut(const wxCommandEvent &filepath) {
    long selected = m_fileList ->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);

    if (selected == -1) {
        wxMessageBox("Please select file or directory!", "Error", wxOK | wxICON_ERROR);
        return;
    }

    wxString name = m_fileList->GetItemText(selected);
    m_clipBoardPath = m_currentPath;
    if (!m_clipBoardPath.EndsWith(wxFileName::GetPathSeparator()))
        m_clipBoardPath += wxFileName::GetPathSeparator();
    m_clipBoardPath += name;
    m_isCut = true;
    m_statusBar->SetStatusText("Cut: " + name);

}

//handling the paste of the selected file/direction function
void FileManagerFrame::Paste(const wxCommandEvent &filepath) {
    {
        if (m_clipBoardPath.IsEmpty())
        {
            wxMessageBox("Nothing to paste! Use Copy or Cut first.", "Error",
                        wxOK | wxICON_ERROR);
            return;
        }

        // Check if source still exists
        if (!wxFileExists(m_clipBoardPath) && !wxFileName::DirExists(m_clipBoardPath))
        {
            wxMessageBox("Source file/directory no longer exists!", "Error",
                        wxOK | wxICON_ERROR);
            m_clipBoardPath = "";
            m_statusBar->SetStatusText("Clipboard empty");
            return;
        }

        wxFileName sourceFile(m_clipBoardPath);
        wxString fileName = sourceFile.GetFullName();

        wxString destPath = m_currentPath;
        if (!destPath.EndsWith(wxFileName::GetPathSeparator()))
            destPath += wxFileName::GetPathSeparator();
        destPath += fileName;

        // Check if trying to paste into same directory
        wxFileName src(m_clipBoardPath);
        wxFileName dst(destPath);

        src.Normalize();
        dst.Normalize();

        if (src.GetFullPath() == dst.GetFullPath())
        {
            wxMessageBox("Cannot paste file into the same location!", "Error",
                        wxOK | wxICON_ERROR);
            return;
        }

        // Check if destination already exists
        if (wxFileExists(destPath) || wxFileName::DirExists(destPath))
        {
            int result = wxMessageBox("File or directory already exists. Overwrite?",
                                    "Confirm Overwrite",
                                    wxYES_NO | wxICON_QUESTION);
            if (result != wxYES)
            {
                return;
            }

            // Remove existing file/directory before pasting
            if (wxFileExists(destPath))
            {
                wxRemoveFile(destPath);
            }
            else if (wxFileName::DirExists(destPath))
            {
                wxFileName::Rmdir(destPath, wxPATH_RMDIR_RECURSIVE);
            }
        }

        bool success = false;

        if (wxFileName::DirExists(m_clipBoardPath))
        {
            // Handle directory
            if (m_isCut)
            {
                // Move directory
                success = wxRenameFile(m_clipBoardPath, destPath);
                if (!success)
                {
                    wxMessageBox("Failed to move directory. Check permissions!", "Error",
                                wxOK | wxICON_ERROR);
                    return;
                }
            }
            else
            {
                // Copy directory
                success = CopyDirectory(m_clipBoardPath, destPath);
                if (!success)
                {
                    wxMessageBox("Failed to copy directory. Check permissions!", "Error",
                                wxOK | wxICON_ERROR);
                    return;
                }
            }
        }
        else
        {
            // Handle file
            if (m_isCut)
            {
                success = wxRenameFile(m_clipBoardPath, destPath, true);
                if (!success)
                {
                    wxMessageBox("Failed to move file. Check permissions!\nSource: " + m_clipBoardPath + "\nDest: " + destPath,
                                "Error", wxOK | wxICON_ERROR);
                    return;
                }
            }
            else
            {
                success = wxCopyFile(m_clipBoardPath, destPath, true);
                if (!success)
                {
                    wxMessageBox("Failed to copy file. Check permissions!\nSource: " + m_clipBoardPath + "\nDest: " + destPath,
                                "Error", wxOK | wxICON_ERROR);
                    return;
                }
            }
        }

        if (success)
        {
            m_clipBoardPath = "";
            m_statusBar->SetStatusText("Clipboard empty");
            LoadDirectory(m_currentPath);
        }
    }
}

//helperfunction that helps us copy a directory into the path that we would like
bool FileManagerFrame::CopyDirectory(const wxString& filepath, const wxString& destpath)
{
    if (!wxFileName::Mkdir(destpath, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL))
    {
        return false;
    }

    wxDir dir(filepath);
    if (!dir.IsOpened())
    {
        return false;
    }

    wxString filename;

    // Copy all files
    bool cont = dir.GetFirst(&filename, wxEmptyString, wxDIR_FILES);
    while (cont)
    {
        wxString srcFile = filepath;
        if (!srcFile.EndsWith(wxFileName::GetPathSeparator()))
            srcFile += wxFileName::GetPathSeparator();
        srcFile += filename;

        wxString dstFile = destpath;
        if (!dstFile.EndsWith(wxFileName::GetPathSeparator()))
            dstFile += wxFileName::GetPathSeparator();
        dstFile += filename;

        if (!wxCopyFile(srcFile, dstFile, true))
        {
            return false;
        }

        cont = dir.GetNext(&filename);
    }

    // Copy all subdirectories recursively
    cont = dir.GetFirst(&filename, wxEmptyString, wxDIR_DIRS);
    while (cont)
    {
        wxString srcDir = filepath;
        if (!srcDir.EndsWith(wxFileName::GetPathSeparator()))
            srcDir += wxFileName::GetPathSeparator();
        srcDir += filename;

        wxString dstDir = destpath;
        if (!dstDir.EndsWith(wxFileName::GetPathSeparator()))
            dstDir += wxFileName::GetPathSeparator();
        dstDir += filename;

        if (!CopyDirectory(srcDir, dstDir))
        {
            return false;
        }

        cont = dir.GetNext(&filename);
    }

    return true;
}

//creating a menu bars with their functions
void FileManagerFrame::CreateMenuBar() {

    //main menu Bar
    wxMenuBar * menuBar = new wxMenuBar();

    //File menu to deal with files
    wxMenu* fileMenu = new wxMenu();
    fileMenu->Append(ID_OPEN, "&Open\tEnter", "Open selected file or directory");
    fileMenu->Append(ID_CREATE_DIR, "&New Folder\tCtrl+N", "Create new directory");
    fileMenu->AppendSeparator();
    fileMenu ->Append(ID_RENAME, "&Rename\tF2", "Rename selected files");
    fileMenu ->Append(ID_DELETE, "&Dlete\tFN+Delete", "Delete Selected Files");
    fileMenu->AppendSeparator();
    fileMenu -> Append(ID_RELOAD, "&Refresh\tF5", "Refresh the current directory");
    fileMenu->AppendSeparator();
    fileMenu -> Append(ID_EXIT, "&Exit\tAlt+F4", "Exit the application");



    //Editing menu to deal with editing of the current directory
    wxMenu* editMenu = new wxMenu();
    editMenu -> Append(ID_COPY, "&Copty\tCtrl+C", "Copy Selected files or directories");
    editMenu -> Append(ID_CUT, "&Cut\tCtrl+X", "Cut selected files or directories");
    editMenu -> Append(ID_PASTE, "&Paste\tCtrl+V", "Paste files or directories");

    //adding both menus to the main one
    menuBar->Append(fileMenu, "File");
    menuBar ->Append (editMenu, "Edit");

    //setting the Menu Bar
    SetMenuBar(menuBar);

    //Giving functions to the main menu bar which will use the functions
    Bind(wxEVT_MENU, &FileManagerFrame::OnOpenFile, this, ID_OPEN);
    Bind(wxEVT_MENU, &FileManagerFrame::CreateNewDir, this, ID_CREATE_DIR);
    Bind(wxEVT_MENU, &FileManagerFrame::OnRenameFile, this, ID_RENAME);
    Bind(wxEVT_MENU, &FileManagerFrame::OnDeleteFile, this, ID_DELETE);
    Bind(wxEVT_MENU, &FileManagerFrame::ReloadFile, this, ID_RELOAD);
    Bind(wxEVT_MENU, &FileManagerFrame::Exit, this, ID_EXIT);

}

//handle the exiting of the function
void FileManagerFrame::Exit(wxCommandEvent &event) {
    Close(true);
}

//main app class that will run the program
class FileManagerApp : public wxApp
{
public:
    virtual bool OnInit();
};

bool FileManagerApp::OnInit()
{
    FileManagerFrame* frame = new FileManagerFrame();
    frame->Show(true);
    return true;
}

wxIMPLEMENT_APP(FileManagerApp);