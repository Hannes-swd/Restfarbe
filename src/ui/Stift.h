#pragma once
// Stiftdruck vom Grafiktablett ueber Windows Ink
void stiftAnmelden(void* hwnd);
bool stiftAktiv(float& druck);     // true, solange der Stift das Papier beruehrt
