// app/api/data/route.js

let latestData = { fillLevel: 0, distance: 0, timestamp: null };

const corsHeaders = {
  'Access-Control-Allow-Origin': '*',
  'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
  'Access-Control-Allow-Headers': 'Content-Type',
};

export async function OPTIONS() {
  return new Response(null, {
    status: 200,
    headers: corsHeaders,
  });
}
//123
export async function GET() {
  return Response.json(latestData, {
    headers: corsHeaders,
  });
}

export async function POST(req) {
  try {
    const body = await req.json();
    const { fillLevel, distance } = body;

    if (typeof fillLevel !== 'number' || typeof distance !== 'number') {
      return Response.json(
        { error: 'Invalid data: fillLevel and distance must be numbers' },
        { status: 400, headers: corsHeaders },
      );
    }

    latestData = {
      fillLevel,
      distance,
      timestamp: new Date().toISOString(),
    };

    console.log('📥 Received from ESP32:', latestData);
    return Response.json(
      { success: true, data: latestData },
      { headers: corsHeaders },
    );
  } catch (error) {
    console.error('❌ Error processing request:', error);
    return Response.json(
      { error: 'Invalid JSON or request format' },
      { status: 400, headers: corsHeaders },
    );
  }
}