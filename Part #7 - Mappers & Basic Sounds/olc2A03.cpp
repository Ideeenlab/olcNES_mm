#include "olc2A03.h"
#include "Bus.h"

/*
	olc::NES - APU
	"Thanks Dad for believing computers were gonna be a big deal..." - javidx9

	License (OLC-3)
	~~~~~~~~~~~~~~~

	Copyright 2018-2019 OneLoneCoder.com

	Redistribution and use in source and binary forms, with or without
	modification, are permitted provided that the following conditions
	are met:

	1. Redistributions or derivations of source code must retain the above
	copyright notice, this list of conditions and the following disclaimer.

	2. Redistributions or derivative works in binary form must reproduce
	the above copyright notice. This list of conditions and the following
	disclaimer must be reproduced in the documentation and/or other
	materials provided with the distribution.

	3. Neither the name of the copyright holder nor the names of its
	contributors may be used to endorse or promote products derived
	from this software without specific prior written permission.

	THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
	"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
	LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
	A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
	HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
	SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
	LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
	DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
	THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
	(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
	OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.


	Relevant Video: https://youtu.be/xdzOvpYPmGE

	Links
	~~~~~
	YouTube:	https://www.youtube.com/javidx9
				https://www.youtube.com/javidx9extra
	Discord:	https://discord.gg/WhwHUMV
	Twitter:	https://www.twitter.com/javidx9
	Twitch:		https://www.twitch.tv/javidx9
	GitHub:		https://www.github.com/onelonecoder
	Patreon:	https://www.patreon.com/javidx9
	Homepage:	https://www.onelonecoder.com

	Author
	~~~~~~
	David Barr, aka javidx9, �OneLoneCoder 2019
*/

uint8_t olc2A03::length_table[] = {  10, 254, 20,  2, 40,  4, 80,  6,
							        160,   8, 60, 10, 14, 12, 26, 14,
							         12,  16, 24, 18, 48, 20, 96, 22,
							        192,  24, 72, 26, 16, 28, 32, 30 };

olc2A03::olc2A03()
{
	noise_seq.sequence = 0xDBDB;
	// Triangle wave uses a 32-step waveform, handled via lookup table in clock()
	triangle_seq.sequence = 0;
	triangle_seq.reload = 0;
}


olc2A03::~olc2A03()
{
}

void olc2A03::cpuWrite(uint16_t addr, uint8_t data)
{
	switch (addr)
	{
	case 0x4000:
		switch ((data & 0xC0) >> 6)
		{
		case 0x00: pulse1_seq.new_sequence = 0b01000000; pulse1_osc.dutycycle = 0.125; break;
		case 0x01: pulse1_seq.new_sequence = 0b01100000; pulse1_osc.dutycycle = 0.250; break;
		case 0x02: pulse1_seq.new_sequence = 0b01111000; pulse1_osc.dutycycle = 0.500; break;
		case 0x03: pulse1_seq.new_sequence = 0b10011111; pulse1_osc.dutycycle = 0.750; break;
		}
		pulse1_seq.sequence = pulse1_seq.new_sequence;
		pulse1_halt = (data & 0x20);
		pulse1_env.volume = (data & 0x0F);
		pulse1_env.disable = (data & 0x10);
		break;

	case 0x4001:
		pulse1_sweep.enabled = data & 0x80;
		pulse1_sweep.period = (data & 0x70) >> 4;
		pulse1_sweep.down = data & 0x08;
		pulse1_sweep.shift = data & 0x07;
		pulse1_sweep.reload = true;
		break;

	case 0x4002:
		pulse1_seq.reload = (pulse1_seq.reload & 0xFF00) | data;
		break;

	case 0x4003:
		pulse1_seq.reload = (uint16_t)((data & 0x07)) << 8 | (pulse1_seq.reload & 0x00FF);
		pulse1_seq.timer = pulse1_seq.reload;
		pulse1_seq.sequence = pulse1_seq.new_sequence;
		pulse1_lc.counter = length_table[(data & 0xF8) >> 3];
		pulse1_env.start = true;
		break;

	case 0x4004:
		switch ((data & 0xC0) >> 6)
		{
		case 0x00: pulse2_seq.new_sequence = 0b01000000; pulse2_osc.dutycycle = 0.125; break;
		case 0x01: pulse2_seq.new_sequence = 0b01100000; pulse2_osc.dutycycle = 0.250; break;
		case 0x02: pulse2_seq.new_sequence = 0b01111000; pulse2_osc.dutycycle = 0.500; break;
		case 0x03: pulse2_seq.new_sequence = 0b10011111; pulse2_osc.dutycycle = 0.750; break;
		}
		pulse2_seq.sequence = pulse2_seq.new_sequence;
		pulse2_halt = (data & 0x20);
		pulse2_env.volume = (data & 0x0F);
		pulse2_env.disable = (data & 0x10);
		break;

	case 0x4005:
		pulse2_sweep.enabled = data & 0x80;
		pulse2_sweep.period = (data & 0x70) >> 4;
		pulse2_sweep.down = data & 0x08;
		pulse2_sweep.shift = data & 0x07;
		pulse2_sweep.reload = true;
		break;

	case 0x4006:
		pulse2_seq.reload = (pulse2_seq.reload & 0xFF00) | data;
		break;

	case 0x4007:
		pulse2_seq.reload = (uint16_t)((data & 0x07)) << 8 | (pulse2_seq.reload & 0x00FF);
		pulse2_seq.timer = pulse2_seq.reload;
		pulse2_seq.sequence = pulse2_seq.new_sequence;
		pulse2_lc.counter = length_table[(data & 0xF8) >> 3];
		pulse2_env.start = true;
		
		break;

	case 0x4008:
		// Triangle linear counter setup
		triangle_linear.control = data & 0x80;
		triangle_halt = data & 0x80;
		triangle_linear.reload = data & 0x7F;
		break;

	case 0x4009:
		// Unused
		break;

	case 0x400A:
		// Triangle timer low
		triangle_seq.reload = (triangle_seq.reload & 0xFF00) | data;
		break;

	case 0x400B:
		// Triangle timer high and length counter load
		triangle_seq.reload = (uint16_t)((data & 0x07)) << 8 | (triangle_seq.reload & 0x00FF);
		triangle_seq.timer = triangle_seq.reload;
		triangle_lc.counter = length_table[(data & 0xF8) >> 3];
		triangle_linear.reload_flag = true;
		break;

	case 0x400C:
		noise_env.volume = (data & 0x0F);
		noise_env.disable = (data & 0x10);
		noise_halt = (data & 0x20);
		break;

	case 0x400E:
		switch (data & 0x0F)
		{
		case 0x00: noise_seq.reload = 0; break;
		case 0x01: noise_seq.reload = 4; break;
		case 0x02: noise_seq.reload = 8; break;
		case 0x03: noise_seq.reload = 16; break;
		case 0x04: noise_seq.reload = 32; break;
		case 0x05: noise_seq.reload = 64; break;
		case 0x06: noise_seq.reload = 96; break;
		case 0x07: noise_seq.reload = 128; break;
		case 0x08: noise_seq.reload = 160; break;
		case 0x09: noise_seq.reload = 202; break;
		case 0x0A: noise_seq.reload = 254; break;
		case 0x0B: noise_seq.reload = 380; break;
		case 0x0C: noise_seq.reload = 508; break;
		case 0x0D: noise_seq.reload = 1016; break;
		case 0x0E: noise_seq.reload = 2034; break;
		case 0x0F: noise_seq.reload = 4068; break;
		}
		break;

	case 0x400F:
		noise_lc.counter = length_table[(data & 0xF8) >> 3];
		noise_env.start = true;
		break;

	case 0x4010:
		// DMC flags and rate
		dmc_irq_enable = data & 0x80;
		dmc_loop = data & 0x40;
		dmc_rate = data & 0x0F;
		if (!dmc_irq_enable)
			dmc_irq_flag = false;
		break;

	case 0x4011:
		// DMC direct load
		dmc_output_level = data & 0x7F;
		break;

	case 0x4012:
		// DMC sample address
		dmc_read.sample_address = 0xC000 | (uint16_t)(data << 6);
		break;

	case 0x4013:
		// DMC sample length
		dmc_read.sample_length = (uint16_t)(data << 4) | 0x0001;
		break;

	case 0x4015: // APU STATUS
		pulse1_enable = data & 0x01;
		pulse2_enable = data & 0x02;
		triangle_enable = data & 0x04;
		noise_enable = data & 0x08;
		dmc_enable = data & 0x10;

		// If DMC is disabled, clear remaining bytes counter
		if (!dmc_enable)
		{
			dmc_read.current_length = 0;
		}
		else if (dmc_read.current_length == 0)
		{
			// Restart sample if enabled and not already playing
			dmc_read.current_address = dmc_read.sample_address;
			dmc_read.current_length = dmc_read.sample_length;
		}

		// Clear DMC IRQ flag
		dmc_irq_flag = false;
		break;

	case 0x4017:
		// Frame counter - not fully implemented
		// This would control 4-step vs 5-step sequencing mode
		break;
	}
}

uint8_t olc2A03::cpuRead(uint16_t addr)
{
	uint8_t data = 0x00;

	if (addr == 0x4015)
	{
		// Status register
		data |= (pulse1_lc.counter > 0) ? 0x01 : 0x00;
		data |= (pulse2_lc.counter > 0) ? 0x02 : 0x00;
		data |= (triangle_lc.counter > 0) ? 0x04 : 0x00;
		data |= (noise_lc.counter > 0) ? 0x08 : 0x00;
		data |= (dmc_read.current_length > 0) ? 0x10 : 0x00;
		data |= dmc_irq_flag ? 0x80 : 0x00;

		// Reading clears DMC IRQ flag
		// Note: Frame IRQ flag (bit 6) not implemented
	}

	return data;
}

void olc2A03::clock()
{
	// Depending on the frame count, we set a flag to tell 
	// us where we are in the sequence. Essentially, changes
	// to notes only occur at these intervals, meaning, in a
	// way, this is responsible for ensuring musical time is
	// maintained.
	bool bQuarterFrameClock = false;
	bool bHalfFrameClock = false;

	dGlobalTime += (0.3333333333 / 1789773);

	
	if (clock_counter % 6 == 0)
	{
		frame_clock_counter++;


		// 4-Step Sequence Mode
		if (frame_clock_counter == 3729)
		{
			bQuarterFrameClock = true;
		}

		if (frame_clock_counter == 7457)
		{
			bQuarterFrameClock = true;
			bHalfFrameClock = true;
		}

		if (frame_clock_counter == 11186)
		{
			bQuarterFrameClock = true;
		}

		if (frame_clock_counter == 14916)
		{
			bQuarterFrameClock = true;
			bHalfFrameClock = true;
			frame_clock_counter = 0;
		}

		// Update functional units

		// Quater frame "beats" adjust the volume envelope
		if (bQuarterFrameClock)
		{
			pulse1_env.clock(pulse1_halt);
			pulse2_env.clock(pulse2_halt);
			noise_env.clock(noise_halt);
		}


		// Half frame "beats" adjust the note length and
		// frequency sweepers
		if (bHalfFrameClock)
		{
			pulse1_lc.clock(pulse1_enable, pulse1_halt);
			pulse2_lc.clock(pulse2_enable, pulse2_halt);
			noise_lc.clock(noise_enable, noise_halt);
			triangle_lc.clock(triangle_enable, triangle_halt);
			pulse1_sweep.clock(pulse1_seq.reload, 0);
			pulse2_sweep.clock(pulse2_seq.reload, 1);
		}

		// Quarter frame clocks also update triangle linear counter
		if (bQuarterFrameClock)
		{
			triangle_linear.clock();
		}

	//	if (bUseRawMode)
		{
			// Update Pulse1 Channel ================================
			pulse1_seq.clock(pulse1_enable, [](uint32_t &s)
			{
				// Shift right by 1 bit, wrapping around
				s = ((s & 0x0001) << 7) | ((s & 0x00FE) >> 1);
			});

		//	pulse1_sample = (double)pulse1_seq.output;
		}
		//else
		{
			pulse1_osc.frequency = 1789773.0 / (16.0 * (double)(pulse1_seq.reload + 1));
			pulse1_osc.amplitude = (double)(pulse1_env.output -1) / 16.0;
			pulse1_sample = pulse1_osc.sample(dGlobalTime);

			if (pulse1_lc.counter > 0 && pulse1_seq.timer >= 8 && !pulse1_sweep.mute && pulse1_env.output > 2)
				pulse1_output += (pulse1_sample - pulse1_output) * 0.5;
			else
				pulse1_output = 0;
		}

		//if (bUseRawMode)
		{
			// Update Pulse1 Channel ================================
			pulse2_seq.clock(pulse2_enable, [](uint32_t &s)
				{
					// Shift right by 1 bit, wrapping around
					s = ((s & 0x0001) << 7) | ((s & 0x00FE) >> 1);
				});

		//	pulse2_sample = (double)pulse2_seq.output;

		}
	//	else
		{
			pulse2_osc.frequency = 1789773.0 / (16.0 * (double)(pulse2_seq.reload + 1));
			pulse2_osc.amplitude = (double)(pulse2_env.output-1) / 16.0;
			pulse2_sample = pulse2_osc.sample(dGlobalTime);

			if (pulse2_lc.counter > 0 && pulse2_seq.timer >= 8 && !pulse2_sweep.mute && pulse2_env.output > 2)
				pulse2_output += (pulse2_sample - pulse2_output) * 0.5;
			else
				pulse2_output = 0;
		}


		noise_seq.clock(noise_enable, [](uint32_t &s)
			{
				s = (((s & 0x0001) ^ ((s & 0x0002) >> 1)) << 14) | ((s & 0x7FFF) >> 1);
			});

		if (noise_lc.counter > 0 && noise_seq.timer >= 8)
		{
			noise_output = (double)noise_seq.output * ((double)(noise_env.output-1) / 16.0);
		}

		// Update Triangle Channel ================================
		// Triangle wave has no volume control, uses linear counter instead
		static const uint8_t triangle_waveform[32] = {
			15, 14, 13, 12, 11, 10,  9,  8,  7,  6,  5,  4,  3,  2,  1,  0,
			 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15
		};

		static uint8_t triangle_step = 0;

		triangle_seq.clock(triangle_enable, [&](uint32_t &s)
		{
			// Advance through the 32-step triangle waveform
			triangle_step = (triangle_step + 1) % 32;
		});

		// Triangle outputs only if length counter and linear counter are non-zero
		if (triangle_lc.counter > 0 && triangle_linear.counter > 0 && triangle_seq.timer >= 2)
		{
			triangle_output = (double)triangle_waveform[triangle_step] / 15.0;
		}
		else
		{
			triangle_output = 0;
		}

		// Update DMC Channel ================================
		// DMC rate table (CPU cycles per sample bit)
		static const uint16_t dmc_rate_table[16] = {
			428, 380, 340, 320, 286, 254, 226, 214,
			190, 160, 142, 128, 106,  84,  72,  54
		};

		// DMC timer countdown
		static uint16_t dmc_timer = 0;

		if (dmc_enable && dmc_read.current_length > 0)
		{
			// Check if we need to read a new sample byte
			if (dmc_read.sample_buffer_empty && dmc_read.current_length > 0)
			{
				// Read sample from CPU memory (requires bus access)
				if (bus_ptr != nullptr)
				{
					dmc_read.sample_buffer = bus_ptr->cpuRead(dmc_read.current_address, true);
					dmc_read.sample_buffer_empty = false;

					// Advance to next byte
					dmc_read.current_address++;
					if (dmc_read.current_address == 0x0000)
						dmc_read.current_address = 0x8000; // Wrap around

					dmc_read.current_length--;

					// Check if sample complete
					if (dmc_read.current_length == 0)
					{
						if (dmc_loop)
						{
							// Restart sample
							dmc_read.current_address = dmc_read.sample_address;
							dmc_read.current_length = dmc_read.sample_length;
						}
						else if (dmc_irq_enable)
						{
							dmc_irq_flag = true;
						}
					}
				}
			}

			// Output bits at the specified rate
			dmc_timer--;
			if (dmc_timer == 0)
			{
				dmc_timer = dmc_rate_table[dmc_rate];

				if (!dmc_output_silence)
				{
					// Shift out a bit
					if (dmc_output_shift & 0x01)
					{
						if (dmc_output_level <= 125)
							dmc_output_level += 2;
					}
					else
					{
						if (dmc_output_level >= 2)
							dmc_output_level -= 2;
					}
					dmc_output_shift >>= 1;
					dmc_output_bits--;

					if (dmc_output_bits == 0)
					{
						dmc_output_bits = 8;

						if (!dmc_read.sample_buffer_empty)
						{
							dmc_output_shift = dmc_read.sample_buffer;
							dmc_output_silence = false;
							dmc_read.sample_buffer_empty = true;
						}
						else
						{
							dmc_output_silence = true;
						}
					}
				}
			}
		}

		dmc_sample = (double)dmc_output_level / 127.0;

		if (!pulse1_enable) pulse1_output = 0;
		if (!pulse2_enable) pulse2_output = 0;
		if (!triangle_enable) triangle_output = 0;
		if (!noise_enable) noise_output = 0;
		if (!dmc_enable) dmc_sample = 0;

	}

	// Frequency sweepers change at high frequency
	pulse1_sweep.track(pulse1_seq.reload);
	pulse2_sweep.track(pulse2_seq.reload);

	pulse1_visual = (pulse1_enable && pulse1_env.output > 1 && !pulse1_sweep.mute) ? pulse1_seq.reload : 2047;
	pulse2_visual = (pulse2_enable && pulse2_env.output > 1 && !pulse2_sweep.mute) ? pulse2_seq.reload : 2047;
	triangle_visual = (triangle_enable && triangle_lc.counter > 0 && triangle_linear.counter > 0) ? triangle_seq.reload : 2047;
	noise_visual = (noise_enable && noise_env.output > 1) ? noise_seq.reload : 2047;

	clock_counter++;
}

double olc2A03::GetOutputSample()
{
	// Use the proper NES audio mixing formula
	// Reference: https://www.nesdev.org/wiki/APU_Mixer

	// Pulse channel mixing
	double pulse_out = 0.0;
	if (pulse1_output != 0.0 || pulse2_output != 0.0)
	{
		pulse_out = 95.88 / ((8128.0 / (pulse1_output * 15.0 + pulse2_output * 15.0)) + 100.0);
	}

	// TND (Triangle, Noise, DMC) mixing
	double tnd_out = 0.0;
	double triangle_val = triangle_output * 15.0;
	double noise_val = noise_output * 15.0;
	double dmc_val = dmc_sample * 127.0;

	if (triangle_val != 0.0 || noise_val != 0.0 || dmc_val != 0.0)
	{
		tnd_out = 159.79 / ((1.0 / (triangle_val / 8227.0 + noise_val / 12241.0 + dmc_val / 22638.0)) + 100.0);
	}

	// Combine and normalize to roughly -0.5 to 0.5 range
	return (pulse_out + tnd_out - 0.5) * 0.5;
}

void olc2A03::reset()
{
}
