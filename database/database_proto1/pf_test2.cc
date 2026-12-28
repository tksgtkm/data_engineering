#include <unistd.h>
#include <iostream>
#include "pf.h"
#include "pf_internal.h"
#include "pf_hashtable.h"

using namespace std;

#define FILE1 "file1"

RC TestPF() {
    PF_Manager pfm;
    PF_FileHandle fh;
    PF_PageHandle ph;
    RC rc;
    char *pData;
    PageNum pageNum;
    int i;

    cout << "Creating file: " << FILE1 << "\n";
    if ((rc = pfm.CreateFile(FILE1)))
        return rc;
    
    cout << "Opening file: " << FILE1 << "\n";
    if ((rc = pfm.OpenFile(FILE1, fh)))
        return rc;
    
    cout << "Allocating " << PF_BUFFER_SIZE << " pages.\n";
    for (i = 0; i < PF_BUFFER_SIZE; i++) {
        if ((rc = fh.AllocatePage(ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
            return rc;
        
        if (i != pageNum) {
            cout << "Page number incorrect: " << (int)pageNum << " " << i << "\n";
            exit(1);
        }

        memcpy(pData, (char *)&pageNum, sizeof(PageNum));
    }

    cout << "Asking for the same pages again.\n";
    for (i = 0; i < PF_BUFFER_SIZE; i++) {
        if ((rc = fh.GetThisPage(i, ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
            return rc;
        if (i != pageNum) {
            cout << "Page number incorrect: " << (int)pageNum << " " << i << "\n";
            exit(1);
        }
    }

    cout << "Unpinning pages.\n";
    for (i = 0; i < PF_BUFFER_SIZE; i++) {
        if ((rc = fh.UnpinPage(i)) || (rc = fh.UnpinPage(i)))
            return rc;
    }

    cout << "Allocating an additional " << PF_BUFFER_SIZE << " pages to clear";
    cout << "out the buffer pool.\n";
    for (i = 0; i < PF_BUFFER_SIZE; i++) {
        if ((rc = fh.AllocatePage(ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
            return rc;
        
        if (i + PF_BUFFER_SIZE != pageNum) {
            cout << "Page number incorrect: " << (int)pageNum << " " << i << "\n";
            exit(1);
        }
        if ((rc = fh.UnpinPage(i + PF_BUFFER_SIZE)))
            return rc;
    }

    cout << "Now asking for the original pages again.\n";
    for (i = 0; i < PF_BUFFER_SIZE; i++) {
        if ((rc = fh.GetThisPage(i, ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
            return rc;
        if (i != pageNum) {
            cout << "Page number incorrect: " << (int)pageNum << " " << i << "\n";
            exit(1);
        }
        if ((rc = fh.UnpinPage(i)))
            return rc;
    }

    cout << "Flushing the File handle to disk.\n";
    if ((rc = fh.FlushPages()))
        return rc;
    
    cout << "Flushing the File handle to disk. (Again)\n";
    if ((rc = fh.FlushPages()))
        return rc;
    
    if ((rc = pfm.CloseFile(fh)))
        return rc;
    
    return 0;
}

int main() {
    RC rc;

    cerr.flush();
    cout.flush();
    cout << "********************\n";
    cout << "Starting PF layer test.\n";

    cout << "----------------------\n";

    unlink(FILE1);

    if ((rc = TestPF())) {
        PF_PrintError(rc);
        return 1;
    }

    cout << "Ending PF layer test.\n";
    cout << "********************\n\n";

    return 0;
}