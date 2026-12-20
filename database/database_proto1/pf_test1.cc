#include <cstdio>
#include <iostream>
#include <cstring>
#include <unistd.h>
#include "pf.h"
#include "pf_internal.h"
#include "pf_hashtable.h"

using namespace std;

#define FILE1 "file1"
#define FILE2 "file2"

RC WriteFile(PF_Manager &pfm, char *fname);
RC PrintFile(PF_FileHandle &fh);
RC ReadFile(PF_Manager &pfm, char *fname);
RC TestPF();
RC TestHash();

RC WriteFile(PF_Manager &pfm, char *fname) {
    PF_FileHandle fh;
    PF_PageHandle ph;
    RC rc;
    char *pData;
    PageNum pageNum;
    int i;

    cout << "Opening file: " << fname << "\n";

    if ((rc = pfm.OpenFile(fname, fh)))
        return rc;
    
    for (i = 0; i < PF_BUFFER_SIZE; i++) {
        if ((rc = fh.AllocatePage(ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
            return rc;
        
        if (i != pageNum) {
            cout << "Page number incorrect: " << (int)pageNum << " " << i << "\n";
            exit(1);
        }

        memcpy(pData, (char *)&pageNum, sizeof(PageNum));

        cout << "Page allocated: " << (int)pageNum << "\n";
    }

    if ((rc = fh.AllocatePage(ph)) != PF_NOBUF) {
        cout << "Pin too many pages shoud fail: ";
        return rc;
    }

    cout << "Unpinning pages and closing the file\n";

    for (i = 0; i < PF_BUFFER_SIZE; i++) {
        if ((rc = fh.UnpinPage(i)))
            return rc;
    }

    if ((rc = pfm.CloseFile(fh)))
        return rc;
    
    return 0;
}

RC PrintFile(PF_FileHandle &fh) {
    PF_PageHandle ph;
    RC rc;
    char *pData;
    PageNum pageNum, temp;

    cout << "Reading file\n";

    if ((rc = fh.GetFirstPage(ph)))
        return rc;
    
    do {
        if ((rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
            return rc;
        
        memcpy((char *)&temp, pData, sizeof(PageNum));
        cout << "Got page: " << (int)pageNum << " " << (int)temp << "\n";

        if ((rc = fh.UnpinPage(pageNum)))
            return rc;
    } while (!(rc = fh.GetNextPage(pageNum, ph)));

    if (rc != PF_EOF)
        return rc;
    
    cout << "EOF reached\n";

    return 0;
}

RC ReadFile(PF_Manager &pfm, char *fname) {
    PF_FileHandle fh;
    RC rc;

    cout << "Opening: " << fname << "\n";

    if ((rc = pfm.OpenFile(fname, fh)) || (rc = PrintFile(fh)) || (rc = pfm.CloseFile(fh)))
        return rc;
    else
        return 0;
}


RC TestPF() {

    PF_Manager pfm;
    PF_FileHandle fh1, fh2;
    PF_PageHandle ph;
    RC rc;
    char *pData;
    PageNum pageNum, temp;
    int i;

    int len;
    pfm.GetBlockSize(len);
    printf("get block size returned %d\n", len);
    cout << "Creating and opening two files\n";

    if ((rc = pfm.CreateFile(FILE1)) ||
        (rc = pfm.CreateFile(FILE2)) ||
         (rc = WriteFile(pfm, (char*)FILE1)) ||
         (rc = ReadFile(pfm, (char*)FILE1)) ||
         (rc = WriteFile(pfm, (char*)FILE2)) ||
         (rc = ReadFile(pfm, (char*)FILE2)) ||
         (rc = pfm.OpenFile(FILE1, fh1)) ||
         (rc = pfm.OpenFile(FILE2, fh2)))
        return rc;
    
    cout << "Disposing of alternate pages\n";

    for (i = 0; i < PF_BUFFER_SIZE; i++) {
        if (i & 1) {
            if ((rc = fh1.DisposePage(i)))
                return rc;
        } else {
            if ((rc = fh2.DisposePage(i)))
                return rc;
        }
    }

    cout << "Closing and destroying both files\n";

    if ((rc = fh1.FlushPages()) ||
         (rc = fh2.FlushPages()) ||
         (rc = pfm.CloseFile(fh1)) ||
         (rc = pfm.CloseFile(fh2)) ||
         (rc = ReadFile(pfm, (char*)FILE1)) ||
         (rc = ReadFile(pfm, (char*)FILE2)) ||
         (rc = pfm.DestroyFile(FILE1)) ||
         (rc = pfm.DestroyFile(FILE2)))
    return(rc);

    cout << "Creating and opening files again\n";

    if ((rc = pfm.CreateFile(FILE1)) ||
         (rc = pfm.CreateFile(FILE2)) ||
         (rc = WriteFile(pfm, (char*)FILE1)) ||
         (rc = WriteFile(pfm, (char*)FILE2)) ||
         (rc = pfm.OpenFile(FILE1, fh1)) ||
         (rc = pfm.OpenFile(FILE2, fh2)))
    return(rc);

    cout << "Allocating additional pages in both files\n";

    for (i = PF_BUFFER_SIZE; i < PF_BUFFER_SIZE * 2; i++) {
        if ((rc = fh2.AllocatePage(ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
            return rc;
        
        if (i != pageNum) {
            cout << "Page number is incorrect:" << (int)pageNum << " " << i << "\n";
            exit(1);
        }

        memcpy(pData, (char *)&pageNum, sizeof(PageNum));

        if ((rc = fh2.MarkDirty(pageNum)) || (rc = fh2.UnpinPage(pageNum)))
            return rc;
        
        if ((rc = fh1.AllocatePage(ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
            return rc;
        
        if (i != pageNum) {
            cout << "Page number is incorrect:" << (int)pageNum << " " << i << "\n";
            exit(1);
        }

        memcpy(pData, (char *)&pageNum, sizeof(PageNum));

        if ((rc = fh1.MarkDirty(pageNum)) || (rc = fh1.UnpinPage(pageNum)))
            return rc;
    }

    cout << "Disposing of alternate additional pages\n";

    for (i = PF_BUFFER_SIZE; i < PF_BUFFER_SIZE * 2; i++) {
        if (i & 1) {
            if ((rc = fh1.DisposePage(i)))
                return rc;
        } else {
            if ((rc = fh2.DisposePage(i)))
                return rc;
        }
    }

    cout << "Getting file 2 remaining additional pages\n";

    for (i = PF_BUFFER_SIZE; i < PF_BUFFER_SIZE * 2; i++) {
        if (i & 1) {
            if ((rc = fh2.GetThisPage(i, ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
                return rc;

            memcpy((char *)&temp, pData, sizeof(PageNum));

            cout << "Page: " << (int)pageNum << " " << (int)temp << "\n";

            if ((rc = fh2.UnpinPage(i)))
                return rc;
        }
    }
    
    cout << "Getting file 1 remaining additional pages\n";

    for (i = PF_BUFFER_SIZE; i < PF_BUFFER_SIZE * 2; i++) {
        if (i & 1) {
            if ((rc = fh1.GetThisPage(i, ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
                return rc;

            memcpy((char *)&temp, pData, sizeof(PageNum));

            cout << "Page: " << (int)pageNum << " " << (int)temp << "\n";

            if ((rc = fh1.UnpinPage(i)))
                return rc;
        }
    }

    cout << "Printing file 2, then file 1\n";
    
    if ((rc = PrintFile(fh2)) || (rc = PrintFile(fh1)))
        return(rc);
    
    cout << "Putting stuff into the holes of file 1\n";

    for (i = 0; i < PF_BUFFER_SIZE / 2; i++) {
        if ((rc = fh1.AllocatePage(ph)) || (rc = ph.GetData(pData)) || (rc = ph.GetPageNum(pageNum)))
            return rc;
        
        memcpy(pData, (char *)&pageNum, sizeof(PageNum));

        if ((rc = fh1.MarkDirty(pageNum)) || (rc = fh1.UnpinPage(pageNum)))
            return rc;
    }

    cout << "Print file 1 and then close both files\n";

    if ((rc = PrintFile(fh1)) || (rc = pfm.CloseFile(fh1)) || (rc = pfm.CloseFile(fh2)))
        return rc;

    cout << "Reopen file 1 and test some error conditions\n";

    if ((rc = pfm.OpenFile(FILE1, fh1)))
        return rc;
    
    if ((rc = fh1.DisposePage(100)) != PF_INVALIDNAME) {
        cout << "Dispose invalid page should fail: ";
        return rc;
    }

    if ((rc = fh1.GetThisPage(1, ph)))
        return rc;
    
    if ((rc = fh1.DisposePage(1)) != PF_PAGEPINNED) {
        cout << "Dispose pinned page shoud fail: ";
        return rc;
    }

    if ((rc = ph.GetData(pData)) ||
         (rc = ph.GetPageNum(pageNum)))
      return(rc);

    memcpy((char *)&temp, pData, sizeof(PageNum));

    if (temp != 1 || pageNum != 1) {
        cout << "Asked for page 1, got: " << (int)pageNum << " " << (int)temp << "\n";
        exit(1);
    }
    
    if ((rc = fh1.UnpinPage(pageNum)))
        return(rc);
        
    if ((rc = fh1.UnpinPage(pageNum)) != PF_PAGEUNPINNED) {
        cout << "Unpin unpinned page should fail: ";
        return(rc);
    }
    
    cout << "Opening file 1 twice, printing out both copies\n";
    
    if ((rc = pfm.OpenFile(FILE1, fh2)))
        return(rc);
        
    if ((rc = PrintFile(fh1)) || (rc = PrintFile(fh2)))
        return(rc);

    cout << "Closing and destroying both files\n";
    
    if ((rc = pfm.CloseFile(fh1)) || (rc = pfm.CloseFile(fh2)) || (rc = pfm.DestroyFile(FILE1)) || (rc = pfm.DestroyFile(FILE2)))
        return(rc);
    
    return 0;
}

RC TestHash() {
    PF_HashTable ht(PF_HASH_TBL_SIZE);
    RC rc;
    int i, s;
    PageNum p;

    cout << "Testing hash table. Inserting entries\n";

    for (i = 1; i < 11; i++) {
        for (p = 1; p < 11; p++) {
            if ((rc = ht.Insert(i, p, i + p)))
                return rc;
        }
    }

    cout << "Searching for entries\n";

    for (i = 1; i < 11; i++) {
        for (p = 1; p < 11; p++) {
            if ((rc = ht.Find(i, p, s)))
                return rc;
        }
    }

    cout << "Deleting entries in reserve order\n";

    for (p = 10; p > 0; p--) {
        for (i = 10; i > 0; i--) {
            if ((rc = ht.Delete(i, p)))
                return rc;
        }
    }

    cout << "Ensuring all entries were deleted\n";

    for (i = 1; i < 11; i++) {
        for (p = 1; p < 11; p++) {
            if ((rc = ht.Find(i, p, s)) != PF_HASHNOTFOUND) {
                cout << "Find deleted hash entry should fail: ";
                return rc;
            }
        }
    }

    return 0;
}


int main() {
    RC rc;

    cerr.flush();
    cout.flush();
    cout << "Starting PF layer test.\n";
    cout.flush();

    unlink(FILE1);
    unlink(FILE2);

    if ((rc = TestPF()) || (rc = TestHash())) {
        PF_PrintError(rc);
        return 1;    
    }

    cout << "Ending PF layer test.\n\n";

    return 0;
}