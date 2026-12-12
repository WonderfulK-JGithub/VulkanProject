#version 120

// Source: https://github.com/DaveH355/clustered-shading

#include "../PipelineLayouts/ClusterComputePipelineLayout.glsl"

uint num_clusters_x = 16;
uint num_clusters_y = 9;
uint num_clusters_z = 24;

vec2 tile_size = vec2(1.f / num_clusters_x,1.f / num_clusters_y);

void main(uvec3 thread_id)
{
    uint tileIndex = gl_WorkGroupID.x + (gl_WorkGroupID.y * gridSize.x) +
    (gl_WorkGroupID.z * gridSize.x * gridSize.y);
    vec2 tileSize = cameraData.resolution / gridSize.xy;

    // tile in screen-space
    vec2 minTile_screenspace = gl_WorkGroupID.xy * tileSize;
    vec2 maxTile_screenspace = (gl_WorkGroupID.xy + 1) * tileSize;

    // convert tile to view space sitting on the near plane
    vec3 minTile = screenToView(minTile_screenspace);
    vec3 maxTile = screenToView(maxTile_screenspace);

    float planeNear =
    zNear * pow(zFar / zNear, gl_WorkGroupID.z / float(gridSize.z));
    float planeFar =
    zNear * pow(zFar / zNear, (gl_WorkGroupID.z + 1) / float(gridSize.z));

    // the line goes from the eye position in view space (0, 0, 0)
    // through the min/max points of a tile to intersect with a given cluster's near-far planes
    vec3 minPointNear =
    lineIntersectionWithZPlane(vec3(0, 0, 0), minTile, planeNear);
    vec3 minPointFar =
    lineIntersectionWithZPlane(vec3(0, 0, 0), minTile, planeFar);
    vec3 maxPointNear =
    lineIntersectionWithZPlane(vec3(0, 0, 0), maxTile, planeNear);
    vec3 maxPointFar =
    lineIntersectionWithZPlane(vec3(0, 0, 0), maxTile, planeFar);

    clusters[tileIndex].minPoint = vec4(min(minPointNear, minPointFar), 0.0);
    clusters[tileIndex].maxPoint = vec4(max(maxPointNear, maxPointFar), 0.0);

    vec3 finalMin = min(minPointNear, minPointFar);
    vec3 finalMax = max(maxPointNear, maxPointFar);
    CluderCellData.clusterCells[cluster_index].minX = finalMin.x;
    CluderCellData.clusterCells[cluster_index].maxX = finalMax.x;
    CluderCellData.clusterCells[cluster_index].minY = finalMin.y;
    CluderCellData.clusterCells[cluster_index].maxY = finalMax.y;
    CluderCellData.clusterCells[cluster_index].minZ = finalMin.z;
    CluderCellData.clusterCells[cluster_index].maxZ = finalMax.z;
}
