# SDR_Capstone_26/27

Dylan remember to do this

Finish FIR filter


My Goat W3 Schools: https://www.w3schools.com/cpp/default.asp
Buffer Resource: https://embeddedartistry.com/blog/2017/05/17/creating-a-circular-buffer-in-c-and-c/
FIR Filter: https://ieeexplore.ieee.org/document/7955680, https://github.com/strath-sdr/dsp_notebooks/blob/main/notebooks/digital_filters/01_digital_filter_design.ipynb

    /*

    This checks to see if the buffer is working
    //create a buffer with a capacity of 5
    Buffer buffer(5);

    buffer.write({0, 1});
    buffer.write({2, 3});
    buffer.write({4, 5});
    buffer.write({6, 7});
    buffer.write({8, 9});
    //buffer.write({10, 11});
    //buffer.write({12, 13});

    //test that the capacity was set correctly
    std::cout << "Capacity: " << buffer.getCapacity() << std::endl;
    std::cout << "Value 1: " << buffer.read() << std::endl;
    std::cout << "Value 2: " << buffer.read() << std::endl;
    std::cout << "Value 3: " << buffer.read() << std::endl;
    std::cout << "Value 4: " << buffer.read() << std::endl;


    std::cout << "Value 8: " << buffer.get(0) << std::endl;
    std::cout << "Value 5: " << buffer.read() << std::endl;

    //NEW TEST
    //This tests taps values to make sure they are correct values. sum should be 1.

    std::vector<float> taps =
        TapGenerator::lowPass(51, 5000, 48000);

    float sum = 0;

    //looking for values 0 and 50 to match. 1 and 49 should also match. and then follow that pattern
    for (int i = 0; i < taps.size(); i++) {
        std::cout << "Tap " << i << ": " << taps[i] << std::endl;
        sum += taps[i];
    }

    std::cout << "Sum: " << sum << std::endl; //should be 1

    */