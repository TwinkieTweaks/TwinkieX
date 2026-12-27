// NetConfig contains parameters to configure the networking. This is present in both CNetClient and
// CNetServer, but we currently only care about the client config. This config contains a value for
// the maximum size of incoming TCP packets.

IntPtr GetNetConfigPtr()
{
	auto client = GetApp().Network.Client;
	auto clientMember = Reflection::TypeOf(client).GetMember("TCPSendingNodTotal");
	if (clientMember is null) {
		warn("Unable to find CNetClient member!");
		return 0;
	}

	return Dev::GetOffsetUint64(client, clientMember.Offset + 4);
}

IntSize GetNetConfigTcpLimitOffset()
{
	return 0x38;
}
