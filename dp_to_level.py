import math
from utils import *

# Seleccion de portacryo y datos
tank = "DWP650-500-2.5" # DWP650-500-1.59 or DWP650-500-2.5
D = portacryo[tank]["Diameter"]
R = D/2
L = portacryo[tank]["Length"]
NC = portacryo[tank]["Nomimal_Capacity"]
EC = portacryo[tank]["Effective_Capacity"]
RC = math.pi * (R**2) * L * 1000 # Real Capacity
FF = portacryo[tank]["Filling_Factor"] # Filling Factor

# Litros = 100%
V100 = NC*FF

# Aceleracion de Gravedad en m/s2
g = 9.81

# Densidad de liquido almancenado
ρ = density["LO2"]

# Presión diferencial (Pa)
HP = 1_520_700 # High-Pressure  in Pascal
LP = 1_516_846 # Low-Pressure in Pascal
ΔP = HP - LP # Differential Pressure in Pascal

# Altura de líquido
h = ΔP / ρ / g 
#H=ΔP÷ρ÷g

# Área en segmento circular
A = R**2 * math.acos((R-h)/R) - (R-H)*math.sqrt(2*R*h - h**2)
# A=R^{2}*\arccos (\frac{R-H}{R})-(R-H)*\sqrt{2*R*H-H^{2}}

# Volumen en metro cúbicos de líquido en estanque
V_L = A*L*1000
# V_{L}=A*L*1000

# Percent
PERCENT = V_L*100/V100
# %=V_{L}*100 \div V_{FF}

print(f"{tank}")
print(f"Diámetro Estanque: {D} m")
print(f"Largo Estanque: {L} m")
print(f"Capacidad Nominal: {NC} L")
print(f"Capacidad Efectiva: {EC} L")
print(f"Capacidad Real: {RC} L")
print(f"Densidad de contenido: {ρ} kg/m3")
print(f"Altura de líquido: {h} m")
print(f"Volumen de líquido en estanque: {round(V_L, 2)} L")
print(f"Porcentaje de líquido: {round(PERCENT, 2)}%")