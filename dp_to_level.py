import math
from utils import *

# Seleccion de portacryo y datos
tank = "DWP650-500-2.5" # DWP650-500-1.59 or DWP650-500-2.5
D = portacryo[tank]["Diameter"]
R = D/2
L = portacryo[tank]["Length"]
NC = portacryo[tank]["Nomimal_Capacity"]
EC = portacryo[tank]["Effective_Capacity"]
RC = math.pi * (R**2) * L # Real Capacity
FF = portacryo[tank]["Filling_Factor"] # Filling Factor

#
L_100 = NC*FF


# Aceleracion de Gravedad en m/s2
g = 9.81

# Densidad de liquido almancenado
RHO = density["LO2"]

# Presión diferencial
PH = 206900 # Pressure High in Pascal
PL = 206843 # Pressure Low in Pascal
DP = 300 #PH - PL

# Altura de líquido
H = DP / RHO / g

# Área en segmento circular
A = R**2 * math.acos((R-H)/R) - (R-H)*math.sqrt(2*R*H - H**2)

# Volumen en metro cúbicos de líquido en estanque
V_L = A*L*1000

# Percent
PERCENT = V_L*100/L_100

print(f"{tank}")
print(f"Diámetro Estanque: {D} m")
print(f"Largo Estanque: {L} m")
print(f"Capacidad Nominal: {NC} L")
print(f"Capacidad Efectiva: {EC} L")
print(f"Capacidad Real: {RC} L")
print(f"Densidad de contenido: {RHO} kg/m3")
print(f"Altura de líquido: {H} m")
print(f"Volumen de líquido en estanque: {round(V_L, 2)} L")
print(f"Porcentaje de líquido: {round(PERCENT, 2)}%")