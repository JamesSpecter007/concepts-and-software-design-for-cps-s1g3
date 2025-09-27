clc, clearvars, close all

%% Lab04: Generation, Processing, and Analysis of Sine Waves

%% 1) Read Data
% Load the provided signal 'signal.csv' using the 'csvread()' function and
% split the signal and time into two separate vectors.

fprintf('1) Start.\n')

% Add your code here
data = readmatrix('signal.csv');
time = data(:, 4);
signal = data(:, 5);

% Plot the signal
figure(1)
subplot(2,1,1)
plot(time, signal)
grid on
title('Sinusoidal Wave')
xlabel('time')
ylabel('amplitude')

fprintf('1) Done.\n')

%% 2/3) Butterworth Filter
% Design a Butterworth filter that fulfills the required characteristics 
% given in the assignment description. Use the built-in functions of
% Matlab. The 'doc' and 'help' functions might be useful to obtain detailed
% information.

% 2) First, calculate the required filter order and cutoff frequency and
% print the result.

fprintf('2) Start.\n')

% Add your code here
Fs = 1 / mean(diff(time));
disp(['Sampling Frequency: ', num2str(Fs), 'Hz']);
nyquist = Fs / 2;

Wp = 30/nyquist; % Passband from 0 to 30 Hz
Ws = 200/nyquist; % Stopband starts at 200Hz
[n, Wn] = buttord(Wp, Ws, 3, 40);

disp(['Filter Order: ', num2str(n)]);
disp(['Natural Frequency (Normalized): ', num2str(Wn)]);
[b, a] = butter(n, Wn);

fprintf('2) Done.\n')

% 3) Calculate the filter coefficients and apply them to the signal, i.e.,
% filter the signal. Plot the filtered signal into the same figure as the
% original signal. Make sure to add a title, the axis descriptions, and a
% legend.

fprintf('3) Start.\n')
filtered_signal = filtfilt(b, a, signal);

subplot(2, 1, 2)
plot(time, filtered_signal)
grid on
title('Filtered Signal')
xlabel('time')
ylabel('amplitude')
fprintf('3) Done.\n')

%% 4. Fourier Transform
% Calculate the single-sided Fourier transform of the filtered signal.

fprintf('4) Start.\n')

% 4.1) First, obtain the length of the original and filtered signal and 
% calculate their means. Print both mean values.
original_mean = mean(signal);
filtered_mean = mean(filtered_signal);

fprintf('Mean of the original signal: %.2f\n', original_mean);
fprintf('Mean of the filtered signal: %.2f\n', filtered_mean);


% 4.2) Do the FFT for both signals; see the docs and lecture slides for
% help. Make sure to remove the mean from the signals.

% 4.2.1.) Original signal

L = length(signal);  % Length of the signal
data_zero_mean = signal - original_mean;  % Remove the mean
Y = fft(data_zero_mean);

% 4.2.2) Filtered signal

filtered_data_zero_mean = filtered_signal - filtered_mean;  % Remove the mean
Y_filtered = fft(filtered_data_zero_mean);

% Computethe single-sided spectrum
P2 = abs(Y / L);
P1 = P2(1:L/2+1);
P1(2:end-1) = 2 * P1(2:end-1);

P2_filtered = abs(Y_filtered / L);
P1_filtered = P2_filtered(1:L/2+1);
P1_filtered(2:end-1) = 2 * P1_filtered(2:end-1);

f = Fs * (0:(L/2)) / L;  % Frequency axis


% 4.2.3) When plotting, only visualize the spectrum of to 500 Hz.


figure(2)

plot(f, P1)
hold on;
plot(f, P1_filtered)
title('Single-Sided Amplitude Spectrum of Original and Filtered Signals')
xlabel('Frequency (Hz)')
ylabel('|P1(f)|')
legend('Original Signal', 'Filtered Signal')
xlim([0 500]);
grid on;

fprintf('4) Done.\n')

%% 5. Frequency Identification
% Write a function that automatically detects a signals frequency based
% on its frequency spectrum. You can assume there's only a single signal
% and noise has been removed. The function must return the amplitude and
% the frequency of this signal.

fprintf('5) Start.\n')

% 5.2) What is the frequency of the signal you have analyzed?

% Check for NaNs or Infs in the filtered signal
if any(isnan(filtered_signal)) || any(isinf(filtered_signal))
    error('Filtered signal contains NaN or Inf values.');
end

% Print filtered signal range
fprintf('Filtered signal min: %.2f, max: %.2f\n', min(filtered_signal), max(filtered_signal));

[amplitude, frequency] = determine_frequency(filtered_signal, Fs);
fprintf('The frequency of the recorded signal is %.2f Hz with an amplitude of %.2f\n', frequency, amplitude);


fprintf('5) Done.\n')

% 5.1) Define function

function [amplitude, frequency] = determine_frequency(signal, Fs)
    %Ensure the signal is zero-mean
    %L = length(signal);
    signal_zero_mean = signal - mean(signal);

    %Perform the FFT
    L = length(signal_zero_mean);
    Y = fft(signal_zero_mean);

    %Compute the two-sided spectrum p2 and then the single -sided spectrum p1    
    P2 = abs(Y / L);
    P1 = P2(1:L/2+1);
    P1(2:end-1) = 2 * P1(2:end-1);
    
    %Find the maximum amplitude and its corresponding freqeuncy index
    [amplitude, index] = max(P1);

    %convert the index to frequency
    frequency = (index-1) * Fs / L;

    % Debug output
    fprintf('Max amplitude: %.2f at index: %d\n', amplitude, index);
end