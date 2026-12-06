#pragma once
#define MCOPYING	    0	   /* Copying */
#define MRENAMING	    2	  /* Renaming */
#define MDELETING	    3	  /* Deleting */
#define MPRINTING	    4	  /* Printing */
#define MMAKEDIR	    5	  /* Creating directory */
#define ECANTFIND	    6	  /* Cannot find */
#define EWRITING	    7	  /* Cannot write to */
#define ERENAMING	    8	  /* Cannot rename file */
#define EDIRNOTEMPTY	    9	  /*  directory is not empty */
#define EDIRISCUR	    10	   /*  directory is the current directory */
#define ECANTDEL	    11	   /* Cannot delete */
#define ECANTPRINT	    12	   /* Cannot access printer */
#define ECOPYTOSAME	    13	   /* Cannot copy file to itself */
#define ECREATE 	    14	   /* Cannot create */
#define EDISKFULL	    15	   /* The disk is full*/

#define EMULFILES	    16	   /* Multiple files not allowed */
#define MSYSERROR	    17	   /* System Error */
#define MENDSESSION	    20	   /* End Session */
#define MGETINFO	    21	   /* Get Info */
#define MMSDOSNAME	    22	   /* Dos window name */
#define MENDMSG 	    23	   /* This will end your Windows session */
#define EINSMEMORY	    24	   /* Not enough memory */
#define EMULDEST	    25	   /* Multiple destinations not allowed */
#define EMULSRCONEDEST	    26	   /* Cannot copy multiple files to one file */
#define ECANTRUN	    27	   /* Cannot run */
#define EVOLSET 	    30	   /* Cannot set the volume name */
#define ECHDIR		    31	   /* Cannot change directory to */

#define ECREATEDIR	    32	   /* Cannot create directory */
#define ENOFILES	    33	   /*  has no files in it */
#define ECANTFORMAT	    35	   /* Cannot format diskette */
#define ENOCONCOPY          40
#define DLICENSE            102     /* License string */
#define DVERSION            103     /* version string */
#define EADMSYS            104     /* admin error */
#define EFORMATN            105
#define EENDSESSION 106
#define EREADDRIVE 107
