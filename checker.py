import networkx as nx

G = nx.DiGraph()
with open(r"C:\Users\Anton\Desktop\hse\opti\lr3_EdmodnsKarp\data\qpbo_problem_2.cleanrescale.bq.max") as f:
    for line in f:
        parts = line.split()
        if not parts: continue
        if parts[0] == 'n' and parts[2] == 's': s = int(parts[1])
        if parts[0] == 'n' and parts[2] == 't': t = int(parts[1])
        if parts[0] == 'a':
            u, v, cap = int(parts[1]), int(parts[2]), int(parts[3])
            if cap < 0: u, v, cap = v, u, -cap  # реверс отрицательных
            G.add_edge(u, v, capacity=cap)

flow, _ = nx.maximum_flow(G, s, t)
print("Max flow:", flow)