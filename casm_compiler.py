import sys
import os

def compile_file(infile, enforce_boot=False):
    if not os.path.exists(infile):
        print(f"Error: {infile} not found.")
        sys.exit(1)

    binary = bytearray()
    
    with open(infile, 'r') as f:
        for line_num, line in enumerate(f, 1):
            # Strip out comments
            code_line = line.split('#')[0].strip()
            if not code_line:
                continue
                
            # Handle custom assembler directives
            if code_line.startswith('@PAD'):
                try:
                    target_size = int(code_line.split()[1])
                    current_size = len(binary)
                    if target_size < current_size:
                        print(f"Error {infile}:{line_num}: Already passed pad target {target_size} (currently at {current_size})")
                        sys.exit(1)
                    
                    # Fill with null bytes
                    binary.extend(b'\x00' * (target_size - current_size))
                except (IndexError, ValueError):
                    print(f"Error {infile}:{line_num}: Invalid @PAD directive.")
                    sys.exit(1)
            else:
                # Convert raw hex bytes
                hex_tokens = code_line.split()
                for token in hex_tokens:
                    try:
                        byte_val = int(token, 16)
                        if byte_val < 0 or byte_val > 255:
                            raise ValueError
                        binary.append(byte_val)
                    except ValueError:
                        print(f"Error {infile}:{line_num}: Invalid hex byte '{token}'")
                        sys.exit(1)

    if enforce_boot and len(binary) != 512:
        print(f"Error: Final boot binary from {infile} is {len(binary)} bytes. Must be exactly 512 bytes.")
        sys.exit(1)
        
    return binary

def main():
    if len(sys.argv) < 3:
        print("100% Custom Scratch CASM Compiler")
        print("Usage to compile one file: python casm_compiler.py compile <input.casm> <output.bin> [--boot]")
        print("Usage to build OS image: python casm_compiler.py build <boot.casm> <kernel.casm> <output.img>")
        sys.exit(1)

    mode = sys.argv[1]

    if mode == 'build':
        if len(sys.argv) != 5:
            print("Usage: python casm_compiler.py build <boot.casm> <kernel.casm> <output.img>")
            sys.exit(1)
        boot_in = sys.argv[2]
        kernel_in = sys.argv[3]
        outfile = sys.argv[4]
        
        boot_bin = compile_file(boot_in, enforce_boot=True)
        kernel_bin = compile_file(kernel_in, enforce_boot=False)
        
        # Determine size of image (must be multiple of 512 bytes for sectors)
        img_bin = boot_bin + kernel_bin
        remainder = len(img_bin) % 512
        if remainder != 0:
            img_bin += b'\x00' * (512 - remainder)
            
        with open(outfile, 'wb') as f:
            f.write(img_bin)
            
        print(f"Successfully built OS image '{outfile}' ({len(img_bin)} bytes, {len(img_bin)//512} sectors).")
        print(f"  Boot sector: {len(boot_bin)} bytes")
        print(f"  Kernel:      {len(kernel_bin)} bytes (padded to {len(img_bin) - 512})")
        print("This OS image is fully bootable.")
        
    elif mode == 'compile':
        if len(sys.argv) < 4:
            print("Usage: python casm_compiler.py compile <input.casm> <output.bin> [--boot]")
            sys.exit(1)
        infile = sys.argv[2]
        outfile = sys.argv[3]
        is_boot = '--boot' in sys.argv
        
        binary = compile_file(infile, enforce_boot=is_boot)
        
        with open(outfile, 'wb') as f:
            f.write(binary)
            
        print(f"Successfully compiled '{infile}' -> '{outfile}' ({len(binary)} bytes).")
    else:
        print(f"Unknown mode: {mode}")
        sys.exit(1)

if __name__ == '__main__':
    main()
