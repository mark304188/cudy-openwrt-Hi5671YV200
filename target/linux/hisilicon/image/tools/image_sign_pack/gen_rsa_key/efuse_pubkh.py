import sys
import os
import hashlib
import binascii

def read_rsa_file(file_path):
    if not os.path.exists(file_path):
        print("The file does not exist or the path is incorrect.")
        return 0, 0
    with open(file_path, 'r') as file:
        lines = file.readlines()
        if len(lines) >= 2:
            N_hex = lines[0].strip()  # Remove leading and trailing whitespace characters
            E_hex = lines[1].strip()  # Remove leading and trailing whitespace characters

            if len(N_hex) != 1024:
                print("Incorrect root public key format.")
                return 0
            if len(E_hex) < len(N_hex):
                E_hex = E_hex.zfill(len(N_hex))

            return f"{N_hex}{E_hex}"
        else:
            print("The file contains less than two lines.")

def reverse_hex(hex_string):
    reversed_hex = ''.join(reversed([hex_string[i:i+2] for i in range(0, len(hex_string), 2)]))
    
    return reversed_hex

def calculate_hash(hex_number):
    byte_string = bytes.fromhex(hex_number)

    hash_value = hashlib.sha256(byte_string).hexdigest()

    hash_value_1 = reverse_hex(hash_value)

    hash_formatted = ' '.join(['0x' + hash_value_1[i:i+2] for i in range(0, len(hash_value_1), 2)])
    
    return hash_formatted

if __name__ == "__main__":
    file_path = sys.argv[1]
    key = read_rsa_file(file_path)
    if key == 0:
        sys.exit(-1)
    hash_result = calculate_hash(key)
    print(f"echo {hash_result} > /sys/devices/platform/efuse/efuse\:sec_logic_key/PubKH")
    
