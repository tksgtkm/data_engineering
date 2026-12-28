#include <iostream>
#include <unistd.h>
#include "pf.h"
#include "pf_internal.h"
#include "pf_hashtable.h"

using namespace std;

#define FILE1 "file1"
#define FILE2 "file2"

RC AllocateChunk(PF_Manager &pfm, int iBlocks, char *ptr[]) {
    RC rc = OK_RC;
    int i;

    cout << "Asking for " << iBlocks << " chunk from the buffer manager.";

    for (i = 0; i < iBlocks; i++) {
        if ((rc = pfm.AllocateBlock(ptr[i])))
            break;
        memcpy(ptr[i], (void *)&i, sizeof(int));
    }

    return rc;
}

RC VerifyChunks(int iBlocks, char *ptr[]) {
    int i;

    cout << "Verifying the contents of " << iBlocks << " chunks from the buffer manager: ";

    for (i = 0; i < iBlocks; i++) {
        int k;
        memcpy((void *)&k, ptr[i], sizeof(int));

        if (k != i)
            return 1;
    }
    return 0;
}

RC DisposeChunk(PF_Manager &pfm, int iBlocks, char *ptr[]) {
    RC rc = OK_RC;
    int i;

    cout << "Disposing of " << iBlocks << " chunks from the buffer manager: ";

    for (i = 0; i < iBlocks; i++) {
        if ((rc = pfm.DisposeBlock(ptr[i])))
            break;
    }

    return rc;
}

RC TestChunk() {
    PF_Manager pfm;
    RC rc;
    char *ptr[10];

    if ((rc = AllocateChunk(pfm, 10, ptr))) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   if ((rc = VerifyChunks(10, ptr))) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   if ((rc = DisposeChunk(pfm, 5, ptr))) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   if ((rc = VerifyChunks(10, ptr))) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   char *ptr2[35];
   if ((rc = AllocateChunk(pfm, 35, ptr2))) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   char *ptr3[1];
   ptr3[0] = NULL;

   if ((rc = AllocateChunk(pfm, 1, ptr3))==0) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   if ((rc = DisposeChunk(pfm, 1, ptr3))==0) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   if ((rc = DisposeChunk(pfm, 35, ptr2))) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   if ((rc = AllocateChunk(pfm, 25, (ptr2 + 10)))) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   if ((rc = VerifyChunks(25, (ptr2+10)))) {
      cout << "FAILED!\a\a\n";
      return rc;
   }
   cout << "Pass\n";

   return 0;

}

int main() {

    RC rc;

    cerr.flush();
    cout.flush();
    cout << "Starting PF Chunk layer test.\n";
    cout.flush();

    if ((rc = TestChunk())) {
        PF_PrintError(rc);
        return 1;
    }

    cout << "Ending PF Chunk layer test.\n\n";

    return 0;
}