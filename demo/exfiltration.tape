Output demo/exfiltration.gif

Set Shell "bash"
Set FontSize 15
Set Width 960
Set Height 620
Set Padding 20
Set Theme "Catppuccin Mocha"
Set TypingSpeed 45ms

Type "./build/rootlock maps/03_zero_day_surge.map"
Enter
Sleep 1.2s

Type "isolate 3 2"
Enter
Sleep 900ms

Type "honeypot 2 6"
Enter
Sleep 900ms

Type "pass"
Enter
Sleep 1.2s

Type "patch 2 6"
Enter
Sleep 1.2s

Type "pass"
Enter
Sleep 1.5s

Type "quit"
Enter
Sleep 500ms