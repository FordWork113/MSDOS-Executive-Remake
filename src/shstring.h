#pragma once
#define MCOPYING	    0	   /* Copying */
#define MRENAMING	    2	  /* Renaming */
#define MDELETING	    3	  /* Deleting */
#define MPRINTING	    4	  /* Printing */
#define MMAKEDIR	    5	  /* Creating directory */
#define ECANTFIND	    6	  /* Cannot find */
#define EWRITING	    7	  /* Cannot write to */
#define ERENAMING	    8	  /* Cannot rename file */
#define EDIRNOTEMPTY	9	  /*  directory is not empty */
#define EDIRISCUR	    10	   /*  directory is the current directory */
#define ECANTDEL	    11	   /* Cannot delete */
#define ECANTPRINT	    12	   /* Cannot access printer */
#define ECOPYTOSAME	    13	   /* Cannot copy file to itself */
#define ECREATE 	    14	   /* Cannot create */
#define EDISKFULL	    15	   /* The disk is full*/

#define EMULFILES	    16	   /* Multiple files not allowed */
#define MSYSERROR	    17	   /* System Error */
#define MENDSESSION	    18	   /* End Session */
#define MGETINFO	    19	   /* Get Info */
#define MMSDOSNAME	    20	   /* Dos window name */
#define MENDMSG 	    21	   /* This will end your Windows session */
#define EINSMEMORY	    22	   /* Not enough memory */
#define EMULDEST	    23	   /* Multiple destinations not allowed */
#define EMULSRCONEDEST	24	   /* Cannot copy multiple files to one file */
#define ECANTRUN	    25	   /* Cannot run */
#define EVOLSET 	    26	   /* Cannot set the volume name */
#define ECHDIR		    27	   /* Cannot change directory to */

#define ECREATEDIR	    28	   /* Cannot create directory */
#define ENOFILES	    29	   /*  has no files in it */
#define ECANTFORMAT	    30	   /* Cannot format diskette */
#define ENOCONCOPY      31

#define DLICENSE        32     /* License string */
#define DVERSION        33     /* version string */
#define EADMSYS         34     /* admin error */
#define EFORMATN        35     /* incorrect format */
#define EREADDRIVE      36     /* Error read drive */
