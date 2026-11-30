#ifndef MIC_H
#define MIC_H

extern short sampleBuffer[];
extern volatile int samplesRead;

void onPDMdata();

#endif