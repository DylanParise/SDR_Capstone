
#ifndef SDR_CAPSTONE_DCBLOCKER_H
#define SDR_CAPSTONE_DCBLOCKER_H

class DCBlocker {
private:
    float alpha;
    float dcEstimate;

public:
    DCBlocker(float alpha);

    float process(float sample);

    float getDcEstimate();

    void reset();

    void setAlpha(float alpha);
    float getAlpha();
};

#endif // SDR_CAPSTONE_DCBLOCKER_H
