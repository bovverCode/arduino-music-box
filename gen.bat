@echo off
python analyze.py 0001.mp3 --name TRACK_1 --sections-at 0,0:23,0:48,1:04,1:37,1:53 --beat-div 2 --out track1.h
python analyze.py 0002.mp3 --name TRACK_2 --sections-at 0,0:36,1:28,2:02,3:49 --beat-div 2 --out track2.h
python analyze.py 0003.mp3 --name TRACK_3 --sections-at 0,0:05,0:30,0:57,1:51,2:18,2:45,3:11,3:35 --beat-div 2 --out track3.h
python analyze.py 0004.mp3 --name TRACK_4 --sections-at 0,0:23,1:16,1:54,2:13,2:33 --out track4.h
python analyze.py 0005.mp3 --name TRACK_5 --sections-at 0,0:18,0:57 --out track5.h