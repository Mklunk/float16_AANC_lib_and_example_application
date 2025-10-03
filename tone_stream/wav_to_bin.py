import sys
import wave
import argparse

parser = argparse.ArgumentParser("wav_to_bin",
                                 description="This program outputs a ready to stream binary file")
parser.add_argument('--in-file', type=str, required=True,
                                  help='input wav file.')
parser.add_argument('--out-file', type=str, required=True,
                                  help='Output binary file.')

args = parser.parse_args()

wav_file = wave.open(args.in_file, "rb")

nb_channels = wav_file.getnchannels()
rate = wav_file.getframerate()
size = wav_file.getsampwidth()
nb_frames = wav_file.getnframes()

print(f"file has {nb_channels} channels, rate is {rate}, sample size is {size} and there are {nb_frames} frames")

print(f"File is {nb_frames/rate} seconds long")

with open(args.out_file, 'wb') as out:
    bin_wav = wav_file.readframes(nb_frames)
    out.write(bin_wav)


wav_file.close()
