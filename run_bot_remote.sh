#!/bin/bash
exec /usr/bin/ssh -T -o BatchMode=yes superomego@192.168.129.155 "./check_kerr_uci"
