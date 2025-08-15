# radio_periph_lab Linux SDR

Note : if you are building in windows and vivado is not installed in c:\Xilinx\Vivado\2022.1, you will have to change one thing
I included the settings64.bat file in the make_project.bat just to save a step.  Change that to your Install directory

run make_project.bat (windows) or make_project.sh (linux) to build the project all the way through SD card creation.  You can of course
edit in the GUI and debug in Vitis GUI afterwards as well.  The Vivado project is in "vivado" and the vitis workspace will be in "vitis"

Only downside of this (haven't fixed it yet) the C code for the processor is copied into the Vitis workspace, not linked from the original
version controlled SRC directory.  So, if you change it, you have to copy it back there.  There is a solution to this of course, but haven't 
done it yet

The base distributed project for the radio peripheral laboratory

A couple of other notes to smooth things along :

- Note that the Makefile that is created for you with the Create/Import peripheral wizard doesn't work when you go to build your software Vitis if you are using Windows.  Before packaging your peripheral, make sure to copy the Makefile from the doug_custom peripheral in this repository in place of the Makefile that the tool created as part of your software driver
- I'm not convinced that right clicking on the "Update Hardware Platform" works when you've changed the underlying hardware XSA file.  The safest thing to do here (this is where the script really helps) is to just delete the entire Vitis directory and regenerate it.  To regenerate a Vitis directory (workspace with all the software), you can certainly do it manually as in all the other labs; however I just run the last line of "make_project.bat" from the command prompt
- Make sure to use a standard command prompt, and not the windows powershell.
- If you are experiencing long build times (i.e. waiting for an excessive amount of time for impl_1 to complete) this may be that you don't have enough memory to handle the level of parallelism that I asked for in the script.  Edit "impl.tcl" to change the line from "-jobs 7" to "-jobs 3" if you don't have 16GB of memory.  Your computer probably doesn't have enough memory to synthesize 7 things in parallel, and is constantly swapping to disk

to run the code, copy over lab8.c and design_1_wrapper.bit.bin to the board. gcc lab8.c -o run
There will be the following menu 


******FPGA LAB AUDIO MENU******
Current frequency is 51000Hz with a phase increment of 0xD1B7
Current Tunning frequency is 50000Hz with a phase increment of 0xD1B7
Stream set to ip of 192.168.1.178 and port 25344
c.) change IP addr
s.) stream ethernet
S.) Stop ethernet stream
1.)Set Frequency ()
u.)Increase Frequency by 100hz
U.)Increase Frequency by 1000hz
d.)Decrease Frequency by 100hz
D.)Decrease Frequency by 1000hz
T.)To set tune Freq
+.)Increase Volume
-.)Decrease Volume
6.)Exit

You can change the ip address, be careful there is no error checking.
The code spins a new thread every time you stream ethernet, so make sure to kill it before spamming it.
